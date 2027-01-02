/* CYBEROS Fond : fond d'écran animé pour Windows 10 et 11, derrière les icônes.
   Un seul petit programme, sans installation, sans droit administrateur, sans crochet et sans injection.
   Il dessine avec Direct3D 11, un écran à la fois, et s'arrête dès que personne ne regarde.

   cyberos_fond.exe                       démarre avec reglages.txt
   cyberos_fond.exe --fenetre             essai dans une simple fenêtre (--agrandie : elle remplit l'écran ; --pleine : sans bord ; --ecran 2 : sur le deuxième)
   cyberos_fond.exe --essai 20            tourne 20 secondes, écrit mesures.txt, puis se ferme
   cyberos_fond.exe --scene bus,plage     un fond par écran (écran principal d'abord)
   cyberos_fond.exe --ips 10              10, 15 ou 30 images par seconde (fonds dessinés)
   cyberos_fond.exe --ips-video 30        la même chose pour les vidéos

   Tes propres fonds vont dans le dossier « mes-fonds », à côté du programme :
     .mp4          vidéo en boucle, sans le son, lue par la puce vidéo de la carte graphique. Si « mes-fonds\1080p » contient
                   une copie du même nom, les écrans de 1200 lignes au plus lisent cette copie : bien moins de mémoire
     .jpg, .png    image fixe : dessinée une fois, puis plus rien
     .jpg animé    la même chose, sortie de l'outil « Animer une image » (dossier animateur) : l'animation est rangée dans le fichier

   cyberos_fond.exe --barre --gadgets     avec la barre en bas des écrans et les gadgets (voir barre.c et gadgets.c ; d'habitude, c'est le menu qui les met)
   cyberos_fond.exe --image a.png         n'affiche rien : dessine l'écran dans une image, avec tes vraies applis, puis se ferme (--ecran 2 : le deuxième)
   cyberos_fond.exe --arret               ferme celui qui tourne */
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define COBJMACROS
#define INITGUID
#define _WIN32_WINNT 0x0A00
#define WINVER 0x0A00
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <knownfolders.h>
#include <d3d10.h>
#include <d3d11.h>
#include <dxgi1_3.h>
#include <wincodec.h>
#include <psapi.h>
#include <dwmapi.h>
#include <propsys.h>
#include <propkey.h>
#include <shlwapi.h>
#include <iphlpapi.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <math.h>
#include <stdio.h>
#include <wchar.h>

#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif
#ifndef DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
#define DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 ((HANDLE)-4)
#endif
#define LIBERER(p) do { if (p) { IUnknown_Release((IUnknown *)(p)); (p) = NULL; } } while (0)
#define NOM L"CYBEROS Fond"
#define MAX_ECRANS 6
#define MAX_SCENES 90
#define WM_ICONE (WM_APP + 1)
#define WM_FERMER (WM_APP + 2)
#define WM_AJOUT (WM_APP + 3)
#define AJOUTER 95                                /* numéro de « Ajouter un fond… » dans le menu d'un écran */

typedef struct {                                  /* une vidéo lue en boucle, sans le son */
    IMFSourceReader *lecteur;
    IMFSample *attente;                           /* l'image suivante, déjà décodée */
    ID3D11Texture2D *tx[2];                       /* luminosité et couleur ; une seule texture quand la carte décode */
    ID3D11ShaderResourceView *vues[2];
    int pas, haut, tl, th, plein, vieux, vues_total, tour, neuf, rate, materiel;   /* haut : lignes décodées ; tl, th : taille des textures */
    double t, suivant, fin, ips, du, der;
    int leger, lignes;                            /* leger : on lit la copie 1080p ; lignes : hauteur du plus grand écran qui montre cette vidéo */
    wchar_t source[MAX_PATH];                     /* le fichier vraiment lu */
} Film;

typedef struct {
    wchar_t cle[32], nom[64];
    int genre;                                    /* 0 fond fourni, 1 vidéo, 2 image animée, 3 image fixe */
    wchar_t fichier[MAX_PATH];                    /* pour les fonds de l'utilisateur */
    Film *film;                                   /* pour une vidéo */
    float F[4], E[4], B[4], G[4], H[4];           /* pour une image animée : forces, ambiance, brume, particules */
    float pos[2], ciel[3], couleur[3], finesse;   /* finesse : nombre de cases des particules */
    int grains, largeur, hauteur, usages;         /* grains : 0 aucun, 1 pluie, 2 pétales ou neige, 3 lueurs */
    ID3D11PixelShader *ps, *ps_grains;
    ID3D11VertexShader *vs_grains;
    ID3D11ShaderResourceView *vues[3];            /* image, ciel nettoyé, zones qui bougent */
} Scene;

typedef struct { float C[4], Q[4], K[4], R[2], T, V, AS, vide[3], F[4], E[4], B[4], G[4], H[4]; } Constantes;

typedef struct {
    HWND fen;
    RECT r;                                       /* en pixels réels, coordonnées du bureau */
    int l, h, nb, principal, cache;
    wchar_t cle[32];
    Scene *scene;
    IDXGISwapChain1 *chaine;
    ID3D11RenderTargetView *cible; ID3D11ShaderResourceView *vue;
    ID3D11Buffer *constantes;
    Constantes c;                                 /* valeurs envoyées à la carte graphique à chaque image */
    double du;                                    /* heure de la prochaine image */
    int montrer;
} Ecran;

static wchar_t dossier[MAX_PATH];
static Scene scenes[MAX_SCENES];
static Ecran ecrans[MAX_ECRANS];
static int nb_scenes, nb_ecrans, ips = 15, ips_video = 30, films_connus, sommeil = 120, mode_fenetre, essai, pause_voulue, ecran_eteint, refaire, eco, peindre, muet;
static wchar_t choix[MAX_ECRANS][32];
static HWND fen_base, fen_hote, fen_essai;
static UINT msg_barre;
static int agrandie, ecran_essai = 1; static wchar_t sortie_image[MAX_PATH];
static ID3D11Device *app;
static ID3D11DeviceContext *ctx;
static ID3D11VertexShader *vs_plein;
static ID3D11SamplerState *lissage;
static ID3D11RasterizerState *trame;
static ID3D11BlendState *melange;
static IWICImagingFactory *wic;
static NOTIFYICONDATAW icone;
static double temps, vitesse;
static void fermer_interface(void), fermer_gpu_interface(void);
typedef struct { ID3D11Query *d, *a, *b; int occupe; } Chrono;
static Chrono chronos[4]; static double gpu_ms; static int gpu_n;

/* ---------- petits outils ---------- */
static void chemin(wchar_t *ch, const wchar_t *f, ...) {      /* toujours terminé, même trop long */
    va_list a; va_start(a, f); _vsnwprintf(ch, MAX_PATH - 1, f, a); va_end(a); ch[MAX_PATH - 1] = 0;
}
static void journal(const wchar_t *f, ...) {
    static int debut = 1;
    wchar_t ch[MAX_PATH], t[700]; char o[2100]; va_list a; HANDLE h; DWORD n; int k;
    if (muet) return;                              /* nouvelles tentatives : une seule fois dans le journal */
    va_start(a, f); k = _vsnwprintf(t, 690, f, a); va_end(a);
    if (k < 0) k = 690;
    t[k] = L'\r'; t[k + 1] = L'\n'; t[k + 2] = 0;
    chemin(ch, sortie_image[0] ? L"%ls\\journal_image.txt" : L"%ls\\journal.txt", dossier);
    h = CreateFileW(ch, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, debut ? CREATE_ALWAYS : OPEN_ALWAYS, 0, NULL); debut = 0;
    if (h == INVALID_HANDLE_VALUE) return;
    SetFilePointer(h, 0, NULL, FILE_END);
    k = WideCharToMultiByte(CP_UTF8, 0, t, -1, o, sizeof o, NULL, NULL);
    if (k > 1) WriteFile(h, o, k - 1, &n, NULL);
    CloseHandle(h);
}
static double horloge(void) { static LARGE_INTEGER f; LARGE_INTEGER t; if (!f.QuadPart) QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return (double)t.QuadPart / f.QuadPart; }
static char *lire(const wchar_t *ch, DWORD *taille) {
    HANDLE h = CreateFileW(ch, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL); DWORD n = 0, t; char *d;
    if (h == INVALID_HANDLE_VALUE) return NULL;
    t = GetFileSize(h, NULL); d = t < (64u << 20) ? HeapAlloc(GetProcessHeap(), 0, t + 1) : NULL;
    if (d) { ReadFile(h, d, t, &n, NULL); d[n] = 0; if (taille) *taille = n; }
    CloseHandle(h); return d;
}
static int nom_valide(const wchar_t *s) { int i; for (i = 0; s[i]; i++) if (!((s[i] >= L'a' && s[i] <= L'z') || (s[i] >= L'0' && s[i] <= L'9') || s[i] == L'-' || s[i] == L'_')) return 0; return i > 0 && i < 32; }

/* ---------- scènes : un dossier par fond, avec l'image, les zones et le petit programme ---------- */
static void lister_scenes(void) {
    wchar_t ch[MAX_PATH]; WIN32_FIND_DATAW f; HANDLE h;
    chemin(ch, L"%ls\\scenes\\*", dossier); h = FindFirstFileW(ch, &f); nb_scenes = 0;
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        char *d, *l; Scene *s = &scenes[nb_scenes];
        if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || !nom_valide(f.cFileName)) continue;
        chemin(ch, L"%ls\\scenes\\%ls\\scene.txt", dossier, f.cFileName);
        if (!(d = lire(ch, NULL))) continue;
        memset(s, 0, sizeof *s); wcscpy(s->cle, f.cFileName);
        if (sscanf(d, "%f %f %f %f %f %f %f %f %d %f", s->pos, s->pos + 1, s->ciel, s->ciel + 1, s->ciel + 2, s->couleur, s->couleur + 1, s->couleur + 2, &s->grains, &s->finesse) == 10) {
            int n = 0; for (l = d; *l && n < 4; l++) if (*l == '\n') n++;
            MultiByteToWideChar(CP_UTF8, 0, l, -1, s->nom, 63); s->nom[wcscspn(s->nom, L"\r\n")] = 0; nb_scenes++;
        }
        HeapFree(GetProcessHeap(), 0, d);
    } while (FindNextFileW(h, &f) && nb_scenes < MAX_SCENES);
    FindClose(h);
}
static const struct { const wchar_t *t; int g; } TYPES[] = { { L".mp4", 1 }, { L".m4v", 1 }, { L".mov", 1 }, { L".wmv", 1 }, { L".webm", 1 }, { L".mkv", 1 }, { L".jpg", 3 }, { L".jpeg", 3 }, { L".png", 3 }, { L".webp", 3 }, { L".bmp", 3 } };
static int genre_de(const wchar_t *fichier) { const wchar_t *p = wcsrchr(fichier, L'.'); int i; for (i = 0; p && i < (int)(sizeof TYPES / sizeof *TYPES); i++) if (!_wcsicmp(p, TYPES[i].t)) return TYPES[i].g; return 0; }
/* l'outil « Animer une image » range l'animation à la fin d'un .jpg normal : réglages, ciel, zones, quatre tailles, puis « CYBFOND1 » */
#define MARQUE "CYBFOND1"
static int est_animee(const wchar_t *ch) { char q[8] = { 0 }; DWORD lu = 0; HANDLE h = CreateFileW(ch, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL); if (h == INVALID_HANDLE_VALUE) return 0; if (SetFilePointer(h, -8, NULL, FILE_END) == INVALID_SET_FILE_POINTER || !ReadFile(h, q, 8, &lu, NULL)) lu = 0; CloseHandle(h); return lu == 8 && !memcmp(q, MARQUE, 8); }
/* les fonds de l'utilisateur : dossier « mes-fonds », un par fichier. Rappelé à l'ouverture du menu, pour voir les nouveaux */
static void lister_mes_fonds(void) {
    static const wchar_t *GENRE[] = { L"", L"vidéo", L"animé", L"image" }; wchar_t ch[MAX_PATH]; WIN32_FIND_DATAW f; HANDLE h; int i, k; UINT controle; if (nb_scenes >= MAX_SCENES) return;
    chemin(ch, L"%ls\\mes-fonds\\*", dossier); h = FindFirstFileW(ch, &f); if (h == INVALID_HANDLE_VALUE) return;
    do {
        Scene *s = &scenes[nb_scenes]; wchar_t *p = wcsrchr(f.cFileName, L'.'), base[MAX_PATH]; int g = genre_de(f.cFileName);
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        chemin(ch, L"%ls\\mes-fonds\\%ls", dossier, f.cFileName); for (i = 0; i < nb_scenes; i++) if (scenes[i].genre && !_wcsicmp(scenes[i].fichier, ch)) g = 0;
        if (!g) continue;
        if (g == 3 && est_animee(ch)) g = 2;
        memset(s, 0, sizeof *s); wcscpy(base, f.cFileName); base[p - f.cFileName] = 0; if ((p = wcsrchr(base, L'.')) && p[1] >= L'0' && p[1] <= L'9') *p = 0;    /* « nom.3840x2160 » devient « nom » */
        /* la clé ne dépend que du nom du fichier, chiffres de contrôle compris : reglages.txt retrouve toujours le bon fond, même avec un nom en japonais */
        for (i = k = 0; base[i] && k < 24; i++) { wchar_t c = towlower(base[i]); if ((c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9')) s->cle[k++] = c; else if (k && s->cle[k - 1] != L'-') s->cle[k++] = L'-'; }
        while (k && s->cle[k - 1] == L'-') s->cle[--k] = 0;
        if (!k) { wcscpy(s->cle, L"fond"); k = 4; }
        for (i = 0, controle = 2166136261u; f.cFileName[i]; i++) controle = (controle ^ towlower(f.cFileName[i])) * 16777619u;
        _snwprintf(s->cle + k, 6, L"-%04x", (controle ^ controle >> 16) & 0xffff);
        for (i = 0; base[i]; i++) if (base[i] == L'-' || base[i] == L'_') base[i] = L' ';
        base[50] = 0; if (g == 2 && wcsstr(base, L"anim")) wcscpy(s->nom, base); else _snwprintf(s->nom, 63, L"%ls (%ls)", base, GENRE[g]); s->genre = g; wcscpy(s->fichier, ch); s->pos[0] = s->pos[1] = .5f;
        if (g == 1 && !(s->film = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof *s->film))) break;
        nb_scenes++; films_connus += g == 1;
    } while (FindNextFileW(h, &f) && nb_scenes < MAX_SCENES);
    FindClose(h);
}
static char *programme(const wchar_t *cle, const wchar_t *fic, DWORD *n) {      /* déjà compilé par D3DCompile, prêt pour la carte graphique */
    wchar_t ch[MAX_PATH]; char *d; chemin(ch, L"%ls\\scenes\\%ls\\%ls", dossier, cle, fic); d = lire(ch, n);
    if (!d || *n < 32 || memcmp(d, "DXBC", 4)) { journal(L"%ls : %ls introuvable ou abîmé", cle, fic); if (d) HeapFree(GetProcessHeap(), 0, d); return NULL; }
    return d;
}
/* une photo de téléphone est souvent couchée, et bien plus grande que l'écran : on la redresse et on la réduit */
static IWICBitmapSource *adapter(IWICBitmapFrameDecode *im) {
    IWICBitmapSource *s = (IWICBitmapSource *)im; IWICMetadataQueryReader *mq = NULL; IWICBitmapScaler *r = NULL; IWICBitmap *c = NULL; IWICBitmapFlipRotator *f = NULL; PROPVARIANT v; UINT w = 0, k = 0, sens = 0; double e;
    IWICBitmapSource_AddRef(s); PropVariantInit(&v);
    if (SUCCEEDED(IWICBitmapFrameDecode_GetMetadataQueryReader(im, &mq))) { if (SUCCEEDED(IWICMetadataQueryReader_GetMetadataByName(mq, L"/app1/ifd/{ushort=274}", &v)) && v.vt == VT_UI2) sens = v.uiVal; PropVariantClear(&v); LIBERER(mq); }
    if (FAILED(IWICBitmapSource_GetSize(s, &w, &k)) || !w || !k) return s;
    e = min(min(8192. / w, 8192. / k), sqrt(16.6e6 / ((double)w * k)));
    if (e < 1 && SUCCEEDED(IWICImagingFactory_CreateBitmapScaler(wic, &r))) { if (SUCCEEDED(IWICBitmapScaler_Initialize(r, s, max(1, (UINT)(w * e)), max(1, (UINT)(k * e)), WICBitmapInterpolationModeFant))) { LIBERER(s); s = (IWICBitmapSource *)r; } else LIBERER(r); }
    if ((sens == 3 || sens == 6 || sens == 8) && SUCCEEDED(IWICImagingFactory_CreateBitmapFromSource(wic, s, WICBitmapCacheOnLoad, &c)) && SUCCEEDED(IWICImagingFactory_CreateBitmapFlipRotator(wic, &f)) && SUCCEEDED(IWICBitmapFlipRotator_Initialize(f, (IWICBitmapSource *)c, sens == 3 ? WICBitmapTransformRotate180 : sens == 6 ? WICBitmapTransformRotate90 : WICBitmapTransformRotate270))) { LIBERER(s); s = (IWICBitmapSource *)f; f = NULL; }
    LIBERER(c); LIBERER(f); return s;
}
/* une image, prise dans un fichier ou déjà en mémoire */
static ID3D11ShaderResourceView *image(const wchar_t *ch, void *mem, DWORD taille, int *l, int *h) {
    IWICBitmapDecoder *dec = NULL; IWICStream *fl = NULL; IWICBitmapFrameDecode *im = NULL; IWICBitmapSource *so = NULL; IWICFormatConverter *cv = NULL; ID3D11Texture2D *tx = NULL; ID3D11ShaderResourceView *v = NULL; UINT w = 0, k = 0; BYTE *px = NULL;
    if (mem && SUCCEEDED(IWICImagingFactory_CreateStream(wic, &fl)) && SUCCEEDED(IWICStream_InitializeFromMemory(fl, mem, taille))) IWICImagingFactory_CreateDecoderFromStream(wic, (IStream *)fl, NULL, WICDecodeMetadataCacheOnDemand, &dec);
    else if (!mem) IWICImagingFactory_CreateDecoderFromFilename(wic, ch, NULL, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec);
    if (dec && SUCCEEDED(IWICBitmapDecoder_GetFrame(dec, 0, &im)) && (so = adapter(im)) &&
        SUCCEEDED(IWICImagingFactory_CreateFormatConverter(wic, &cv)) && SUCCEEDED(IWICFormatConverter_Initialize(cv, so, &GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, NULL, 0, WICBitmapPaletteTypeCustom)) &&
        SUCCEEDED(IWICFormatConverter_GetSize(cv, &w, &k)) && w && k && w <= 8192 && k <= 8192 && (px = VirtualAlloc(NULL, (SIZE_T)w * k * 4, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)) && SUCCEEDED(IWICFormatConverter_CopyPixels(cv, NULL, w * 4, w * k * 4, px))) {
        D3D11_TEXTURE2D_DESC d = { w, k, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE, 0, 0 }; D3D11_SUBRESOURCE_DATA s = { px, w * 4, 0 };
        if (SUCCEEDED(ID3D11Device_CreateTexture2D(app, &d, &s, &tx))) ID3D11Device_CreateShaderResourceView(app, (ID3D11Resource *)tx, NULL, &v);
        if (l) *l = w;
        if (h) *h = k;
    }
    if (px) VirtualFree(px, 0, MEM_RELEASE);
    LIBERER(tx); LIBERER(cv); LIBERER(so); LIBERER(im); LIBERER(dec); LIBERER(fl); return v;
}
static ID3D11ShaderResourceView *image_scene(const wchar_t *cle, const wchar_t *fic, int *l, int *h) { wchar_t ch[MAX_PATH]; chemin(ch, L"%ls\\scenes\\%ls\\%ls", dossier, cle, fic); return image(ch, NULL, 0, l, h); }

/* ---------- images de l'utilisateur, fixes ou animées : un seul programme pour toutes ---------- */
#include "generique.h"
static int charger_image(Scene *s) {
    DWORD n = 0, t[4] = { 0 }; char *d = lire(s->fichier, &n), tx[1500]; int i, g = 0, bon = 0; float *v[] = { s->pos, s->pos + 1, s->F, s->F + 1, s->F + 2, s->F + 3, s->E, s->E + 1, s->E + 2, s->E + 3, s->B, s->B + 1, s->B + 2 }, q[9] = { 0 };
    if (!d) return 0;
    memset(s->F, 0, sizeof s->F); memset(s->E, 0, sizeof s->E); memset(s->B, 0, sizeof s->B); s->pos[0] = s->pos[1] = .5f; s->grains = 0;
    if (n > 24 && !memcmp(d + n - 8, MARQUE, 8)) {
        memcpy(t, d + n - 24, 16);
        if (t[0] && t[1] < sizeof tx && t[3] && (UINT64)t[0] + t[1] + t[2] + t[3] + 24 == n) {
            char *l = tx; int k = 0; memcpy(tx, d + t[0], t[1]); tx[t[1]] = 0;
            for (i = 0; i < 13; i++) if (sscanf(l, "%f%n", v[i], &k) == 1 && isfinite(*v[i])) l += k; else break;
            bon = i == 13 && sscanf(l, "%d %f %f %f %f %f %f %f %f %f", &g, q, q + 1, q + 2, q + 3, q + 4, q + 5, q + 6, q + 7, q + 8) == 10;
            for (i = 0; i < 9; i++) if (!isfinite(q[i])) bon = 0;
            for (i = 0; i < 4; i++) { s->F[i] = min(2.f, max(0.f, s->F[i])); if (i < 3) s->E[i] = min(2.f, max(0.f, s->E[i])); if (i < 2) s->pos[i] = min(1.f, max(0.f, s->pos[i])); }
        }
    }
    s->genre = bon ? 2 : 3; s->vues[0] = image(NULL, d, bon ? t[0] : n, &s->largeur, &s->hauteur);
    if (bon) {
        char *o = d + t[0] + t[1]; if (g < 0 || g > 6 || q[0] < .5f || q[0] > 30) g = 0;
        s->grains = !g ? 0 : g == 1 ? 1 : g < 5 ? 2 : 3; s->finesse = s->G[0] = q[0]; s->G[1] = min(1.f, max(0.f, q[1])); memcpy(s->couleur, q + 2, 12); memcpy(s->H, q + 5, 16);
        if (t[2]) s->vues[1] = image(NULL, o, t[2], NULL, NULL);
        s->vues[2] = image(NULL, o + t[2], t[3], NULL, NULL);
    } else {
        static const BYTE RIEN[4] = { 0, 0, 0, 255 }; D3D11_TEXTURE2D_DESC td = { 1, 1, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE, 0, 0 }; D3D11_SUBRESOURCE_DATA sd = { RIEN, 4, 0 }; ID3D11Texture2D *x = NULL;
        memset(s->F, 0, sizeof s->F); memset(s->E, 0, sizeof s->E); s->pos[0] = s->pos[1] = .5f;      /* des réglages lus à moitié ne servent pas */
        if (SUCCEEDED(ID3D11Device_CreateTexture2D(app, &td, &sd, &x))) { ID3D11Device_CreateShaderResourceView(app, (ID3D11Resource *)x, NULL, &s->vues[2]); LIBERER(x); }
    }
    HeapFree(GetProcessHeap(), 0, d);
    ID3D11Device_CreatePixelShader(app, G_IMAGE, sizeof G_IMAGE, NULL, &s->ps);
    if (s->grains == 1) { ID3D11Device_CreateVertexShader(app, G_PLUIE_VS, sizeof G_PLUIE_VS, NULL, &s->vs_grains); ID3D11Device_CreatePixelShader(app, G_PLUIE_PS, sizeof G_PLUIE_PS, NULL, &s->ps_grains); }
    if (s->grains == 2) { ID3D11Device_CreateVertexShader(app, G_FEUILLE_VS, sizeof G_FEUILLE_VS, NULL, &s->vs_grains); ID3D11Device_CreatePixelShader(app, G_FEUILLE_PS, sizeof G_FEUILLE_PS, NULL, &s->ps_grains); }
    if (s->grains == 3) { ID3D11Device_CreateVertexShader(app, G_LUEUR_VS, sizeof G_LUEUR_VS, NULL, &s->vs_grains); ID3D11Device_CreatePixelShader(app, G_LUEUR_PS, sizeof G_LUEUR_PS, NULL, &s->ps_grains); }
    return s->ps && s->vues[0] && s->vues[2];
}
/* ---------- vidéos : Media Foundation, le lecteur fourni avec Windows. Chargé seulement s'il y a une vidéo ---------- */
#include "video.h"
static struct { int etat; HRESULT (WINAPI *demarrer)(ULONG, DWORD); HRESULT (WINAPI *arreter)(void); HRESULT (WINAPI *attributs)(IMFAttributes **, UINT32); HRESULT (WINAPI *genre)(IMFMediaType **); HRESULT (WINAPI *gerant)(UINT *, IMFDXGIDeviceManager **); HRESULT (WINAPI *ouvrir)(LPCWSTR, IMFAttributes *, IMFSourceReader **); } mf;
static const GUID AUCUN;                           /* unité de temps par défaut */
static IMFDXGIDeviceManager *gerant;               /* prête notre carte graphique au lecteur, pour qu'elle décode elle-même */
static int charger_mf(void) {
    HMODULE a, b; if (mf.etat) return mf.etat > 0;
    mf.etat = -1; a = LoadLibraryExW(L"mfplat.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32); b = LoadLibraryExW(L"mfreadwrite.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!a || !b) { journal(L"Vidéos : ce Windows n’a pas le lecteur multimédia (Media Foundation)"); return 0; }
    mf.demarrer = (void *)GetProcAddress(a, "MFStartup"); mf.arreter = (void *)GetProcAddress(a, "MFShutdown"); mf.attributs = (void *)GetProcAddress(a, "MFCreateAttributes"); mf.genre = (void *)GetProcAddress(a, "MFCreateMediaType"); mf.gerant = (void *)GetProcAddress(a, "MFCreateDXGIDeviceManager"); mf.ouvrir = (void *)GetProcAddress(b, "MFCreateSourceReaderFromURL");
    if (mf.demarrer && mf.arreter && mf.attributs && mf.genre && mf.gerant && mf.ouvrir && SUCCEEDED(mf.demarrer(MF_VERSION, MFSTARTUP_LITE))) mf.etat = 1;
    return mf.etat > 0;
}
static void fermer_lecteur(Film *f) { LIBERER(f->attente); LIBERER(f->lecteur); }
static void oublier_images(Film *f) { int i; for (i = 0; i < 2; i++) { LIBERER(f->vues[i]); LIBERER(f->tx[i]); } f->tl = f->th = 0; }
static int lire_format(Scene *s) {
    Film *f = s->film; IMFMediaType *m = NULL; UINT64 v = 0; UINT32 u = 0; MFVideoArea z; UINT32 n = 0;
    if (FAILED(IMFSourceReader_GetCurrentMediaType(f->lecteur, MF_SOURCE_READER_FIRST_VIDEO_STREAM, &m))) return 0;
    if (SUCCEEDED(IMFMediaType_GetUINT64(m, &MF_MT_FRAME_SIZE, &v))) { s->largeur = (int)(v >> 32); s->hauteur = f->haut = (int)(v & 0xffffffff); }
    f->pas = s->largeur; if (SUCCEEDED(IMFMediaType_GetUINT32(m, &MF_MT_DEFAULT_STRIDE, &u)) && (int)u > 0) f->pas = (int)u;
    if (SUCCEEDED(IMFMediaType_GetBlob(m, &MF_MT_MINIMUM_DISPLAY_APERTURE, (UINT8 *)&z, sizeof z, &n)) && n == sizeof z && z.Area.cx > 0 && z.Area.cy > 0) { s->largeur = z.Area.cx; s->hauteur = z.Area.cy; }
    f->ips = 30; if (SUCCEEDED(IMFMediaType_GetUINT64(m, &MF_MT_FRAME_RATE, &v)) && (v & 0xffffffff)) { double k = (double)(v >> 32) / (double)(v & 0xffffffff); if (k >= 1 && k <= 240) f->ips = k; }
    f->plein = SUCCEEDED(IMFMediaType_GetUINT32(m, &MF_MT_VIDEO_NOMINAL_RANGE, &u)) && u == MFNominalRange_0_255;
    f->vieux = SUCCEEDED(IMFMediaType_GetUINT32(m, &MF_MT_YUV_MATRIX, &u)) ? u == MFVideoTransferMatrix_BT601 : s->hauteur < 700;
    LIBERER(m); return s->largeur >= 16 && s->hauteur >= 16;
}
static int ouvrir_lecteur(Scene *s, IMFDXGIDeviceManager *g) {
    Film *f = s->film; IMFAttributes *a = NULL; IMFMediaType *m = NULL; HRESULT hr; int i; static const GUID *FORMES[] = { &MFVideoFormat_NV12, &MFVideoFormat_P010 };
    if (!charger_mf() || FAILED(mf.attributs(&a, 4))) return 0;
    if (g) { IMFAttributes_SetUnknown(a, &MF_SOURCE_READER_D3D_MANAGER, (IUnknown *)g); IMFAttributes_SetUINT32(a, &MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, TRUE); }
    IMFAttributes_SetUINT32(a, &MF_LOW_LATENCY, TRUE);                                       /* moins d'images gardées d'avance, donc moins de mémoire */
    hr = mf.ouvrir(f->source, a, &f->lecteur); LIBERER(a);
    if (SUCCEEDED(hr)) { IMFSourceReader_SetStreamSelection(f->lecteur, MF_SOURCE_READER_ALL_STREAMS, FALSE); hr = IMFSourceReader_SetStreamSelection(f->lecteur, MF_SOURCE_READER_FIRST_VIDEO_STREAM, TRUE); }
    if (SUCCEEDED(hr)) for (hr = E_FAIL, i = 0; i < (g ? 2 : 1) && FAILED(hr); i++) if (SUCCEEDED(mf.genre(&m))) { IMFMediaType_SetGUID(m, &MF_MT_MAJOR_TYPE, &MFMediaType_Video); IMFMediaType_SetGUID(m, &MF_MT_SUBTYPE, FORMES[i]); hr = IMFSourceReader_SetCurrentMediaType(f->lecteur, MF_SOURCE_READER_FIRST_VIDEO_STREAM, NULL, m); LIBERER(m); }
    if (SUCCEEDED(hr) && lire_format(s)) { f->materiel = g != NULL; f->t = f->suivant = f->fin = 0; f->tour = 0; return 1; }
    fermer_lecteur(f); if (!g) journal(L"%ls : Windows ne sait pas lire ce fichier (%08lx)", f->leger ? L"Copie 1080p" : s->nom, hr);
    if (!g && f->leger) { f->leger = 0; wcscpy(f->source, s->fichier); return (gerant && ouvrir_lecteur(s, gerant)) || ouvrir_lecteur(s, NULL); }      /* copie abîmée ou pas finie : on lit l'originale */
    return 0;
}
static void choisir_copie(Scene *s, int lignes) {  /* la copie 1080p suffit tant qu'aucun écran plus grand ne montre cette vidéo */
    Film *f = s->film; const wchar_t *p = wcsrchr(s->fichier, L'\\'); wchar_t ch[MAX_PATH]; int leger;
    f->lignes = s->usages ? max(f->lignes, lignes) : lignes; chemin(ch, L"%.*ls\\1080p%ls", (int)(p - s->fichier), s->fichier, p);
    leger = f->lignes <= 1200 && GetFileAttributesW(ch) != INVALID_FILE_ATTRIBUTES; if (f->source[0] && leger == f->leger) return;
    if (f->lecteur) fermer_lecteur(f);
    f->leger = leger; wcscpy(f->source, leger ? ch : s->fichier); if (leger) journal(L"%ls : copie 1080p, assez fine pour cet écran", s->nom);
}
static int preparer_textures(Film *f, DXGI_FORMAT forme, int l, int h) {     /* forme 0 : Windows décode lui-même, on range luminosité et couleur à part */
    D3D11_TEXTURE2D_DESC d = { l, h, 1, 1, forme ? forme : DXGI_FORMAT_R8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, 0 }; D3D11_SHADER_RESOURCE_VIEW_DESC v; HRESULT hr;
    if (f->vues[0] && f->vues[1] && f->tl == l && f->th == h && !f->tx[1] == !!forme) return 1;
    oublier_images(f); memset(&v, 0, sizeof v); v.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D; v.Texture2D.MipLevels = 1;
    hr = ID3D11Device_CreateTexture2D(app, &d, NULL, &f->tx[0]);
    if (SUCCEEDED(hr) && !forme) { d.Width = (l + 1) / 2; d.Height = (h + 1) / 2; d.Format = DXGI_FORMAT_R8G8_UNORM; hr = ID3D11Device_CreateTexture2D(app, &d, NULL, &f->tx[1]); }
    v.Format = forme == DXGI_FORMAT_P010 ? DXGI_FORMAT_R16_UNORM : DXGI_FORMAT_R8_UNORM; if (SUCCEEDED(hr)) hr = ID3D11Device_CreateShaderResourceView(app, (ID3D11Resource *)f->tx[0], &v, &f->vues[0]);
    v.Format = forme == DXGI_FORMAT_P010 ? DXGI_FORMAT_R16G16_UNORM : DXGI_FORMAT_R8G8_UNORM; if (SUCCEEDED(hr)) hr = ID3D11Device_CreateShaderResourceView(app, (ID3D11Resource *)(forme ? f->tx[0] : f->tx[1]), &v, &f->vues[1]);
    if (FAILED(hr)) { oublier_images(f); return 0; }
    f->tl = l; f->th = h; return 1;
}
static int deposer(Scene *s, IMFSample *e) {      /* copie l'image décodée dans nos textures */
    Film *f = s->film; IMFMediaBuffer *b = NULL; IMFDXGIBuffer *g = NULL; IMF2DBuffer *d2 = NULL; ID3D11Texture2D *t = NULL; int ok = 0;
    if (FAILED(IMFSample_GetBufferByIndex(e, 0, &b))) return 0;
    if (f->materiel && SUCCEEDED(IMFMediaBuffer_QueryInterface(b, &IID_IMFDXGIBuffer, (void **)&g)) && SUCCEEDED(IMFDXGIBuffer_GetResource(g, &IID_ID3D11Texture2D, (void **)&t))) {
        UINT k = 0; D3D11_TEXTURE2D_DESC d; IMFDXGIBuffer_GetSubresourceIndex(g, &k); ID3D11Texture2D_GetDesc(t, &d);
        if (preparer_textures(f, d.Format, d.Width, d.Height)) { ID3D11DeviceContext_CopySubresourceRegion(ctx, (ID3D11Resource *)f->tx[0], 0, 0, 0, 0, (ID3D11Resource *)t, k, NULL); ok = 1; }
    } else {
        BYTE *o = NULL; LONG pas = f->pas; DWORD n = 0; int deux = SUCCEEDED(IMFMediaBuffer_QueryInterface(b, &IID_IMF2DBuffer, (void **)&d2)) && SUCCEEDED(IMF2DBuffer_Lock2D(d2, &o, &pas));
        if (!deux && SUCCEEDED(IMFMediaBuffer_Lock(b, &o, NULL, &n)) && (pas <= 0 || (UINT64)pas * f->haut * 3 / 2 > n)) pas = 0;
        if (o && pas > 0 && preparer_textures(f, 0, s->largeur & ~1, s->hauteur & ~1)) {
            ID3D11DeviceContext_UpdateSubresource(ctx, (ID3D11Resource *)f->tx[0], 0, NULL, o, pas, 0); ID3D11DeviceContext_UpdateSubresource(ctx, (ID3D11Resource *)f->tx[1], 0, NULL, o + (SIZE_T)pas * f->haut, pas, 0); ok = 1; }
        if (deux) IMF2DBuffer_Unlock2D(d2); else if (o) IMFMediaBuffer_Unlock(b);
    }
    LIBERER(t); LIBERER(g); LIBERER(d2); LIBERER(b); return ok;
}
static int avancer(Scene *s, double dt) {         /* avance de dt secondes ; rend 1 si l'image a changé */
    Film *f = s->film; IMFSample *e = NULL; int n, ok = 0;
    if (f->rate > 3 || (!f->lecteur && !(gerant && ouvrir_lecteur(s, gerant)) && !ouvrir_lecteur(s, NULL))) { f->rate++; return 0; }
    f->t += dt;
    for (n = 0; n < 12; n++) {
        if (!f->attente) {
            DWORD dr = 0; LONGLONG ts = 0; HRESULT hr = IMFSourceReader_ReadSample(f->lecteur, MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, NULL, &dr, &ts, &f->attente);
            if (FAILED(hr) || (dr & MF_SOURCE_READERF_ERROR)) { journal(L"%ls : lecture interrompue (%08lx)", s->nom, hr); fermer_lecteur(f); if (f->materiel && ++f->rate == 1) { LIBERER(gerant); journal(L"Vidéos : la carte ne décode pas ce fichier, le processeur prend le relais"); } break; }
            if (dr & (MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED | MF_SOURCE_READERF_NATIVEMEDIATYPECHANGED)) lire_format(s);
            if (dr & MF_SOURCE_READERF_ENDOFSTREAM) {                                              /* fin : on repart du début */
                PROPVARIANT p; memset(&p, 0, sizeof p); p.vt = VT_I8; if (!f->tour) { f->rate = 9; break; }
                IMFSourceReader_SetCurrentPosition(f->lecteur, &AUCUN, &p); f->t = max(0, f->t - f->fin); f->tour = 0; continue;
            }
            if (!f->attente) continue;
            f->suivant = ts / 1e7; f->tour++;
        }
        if (f->suivant > f->t && f->vues[0]) break;
        LIBERER(e); e = f->attente; f->attente = NULL; f->fin = f->suivant + 1 / f->ips;
    }
    if (n == 12 && f->attente) f->t = f->suivant;                                                  /* trop de retard : on ne court pas après */
    if (e) { ok = deposer(s, e); LIBERER(e); f->vues_total += ok; }
    return ok;
}
static void vider_scene(Scene *s) { int i; if (s->film) { fermer_lecteur(s->film); oublier_images(s->film); } LIBERER(s->ps); LIBERER(s->ps_grains); LIBERER(s->vs_grains); for (i = 0; i < 3; i++) LIBERER(s->vues[i]); }
static Scene *prendre_scene(const wchar_t *cle, int lignes) {   /* lignes : hauteur de l'écran qui la demande */
    int i; Scene *s = NULL; char *b; DWORD n;
    for (i = 0; i < nb_scenes; i++) if (!wcscmp(scenes[i].cle, cle)) s = &scenes[i];
    for (i = 0; !s && i < nb_scenes; i++) { n = (DWORD)wcslen(scenes[i].cle); if (scenes[i].genre && wcslen(cle) + 5 == n && !wcsncmp(scenes[i].cle, cle, n - 5)) s = &scenes[i]; }      /* écrit à la main, sans les chiffres de contrôle */
    if (!s) return NULL;
    if (s->genre >= 2) {
        if (!s->ps && !charger_image(s)) { journal(L"%ls : fichier illisible", s->nom); vider_scene(s); return NULL; }
    } else if (s->film) {
        if (!s->ps) ID3D11Device_CreatePixelShader(app, VIDEO, sizeof VIDEO, NULL, &s->ps);
        s->film->rate = 0; s->film->du = s->film->der = 0; choisir_copie(s, lignes);
        if (!s->ps || (!s->film->vues[0] && !avancer(s, 0) && !avancer(s, 0))) { vider_scene(s); return NULL; }
    } else if (!s->ps) {
        if ((b = programme(s->cle, L"image.cso", &n))) { ID3D11Device_CreatePixelShader(app, b, n, NULL, &s->ps); HeapFree(GetProcessHeap(), 0, b); }
        if (s->grains) {
            if ((b = programme(s->cle, L"grains_vs.cso", &n))) { ID3D11Device_CreateVertexShader(app, b, n, NULL, &s->vs_grains); HeapFree(GetProcessHeap(), 0, b); }
            if ((b = programme(s->cle, L"grains_ps.cso", &n))) { ID3D11Device_CreatePixelShader(app, b, n, NULL, &s->ps_grains); HeapFree(GetProcessHeap(), 0, b); }
        }
        s->vues[0] = image_scene(s->cle, L"fond.jpg", &s->largeur, &s->hauteur); s->vues[1] = image_scene(s->cle, L"ciel.jpg", NULL, NULL); s->vues[2] = image_scene(s->cle, L"zones.png", NULL, NULL);
        if (!s->ps || !s->vues[0] || !s->vues[2]) { journal(L"%ls : scène incomplète", s->cle); vider_scene(s); return NULL; }
    }
    s->usages++; return s;
}
static void rendre_scene(Scene *s) { if (s && --s->usages <= 0) { s->usages = 0; vider_scene(s); } }

/* ---------- carte graphique ---------- */
#include "plein.h"
static void fermer_carte(void) {
    int i; fermer_gpu_interface(); for (i = 0; i < nb_scenes; i++) { vider_scene(&scenes[i]); scenes[i].usages = 0; }
    for (i = 0; i < 4; i++) { LIBERER(chronos[i].d); LIBERER(chronos[i].a); LIBERER(chronos[i].b); chronos[i].occupe = 0; }
    LIBERER(gerant); LIBERER(vs_plein); LIBERER(lissage); LIBERER(trame); LIBERER(melange); if (ctx) { ID3D11DeviceContext_ClearState(ctx); ID3D11DeviceContext_Flush(ctx); } LIBERER(ctx); LIBERER(app);
}
static int ouvrir_carte(void) {
    D3D_FEATURE_LEVEL n[] = { D3D_FEATURE_LEVEL_11_0 }; HRESULT hr; IDXGIDevice1 *x = NULL;
    D3D11_SAMPLER_DESC s = { D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT, D3D11_TEXTURE_ADDRESS_CLAMP, D3D11_TEXTURE_ADDRESS_CLAMP, D3D11_TEXTURE_ADDRESS_CLAMP, 0, 1, D3D11_COMPARISON_NEVER, { 0 }, 0, D3D11_FLOAT32_MAX };
    D3D11_RASTERIZER_DESC r = { D3D11_FILL_SOLID, D3D11_CULL_NONE, FALSE, 0, 0, 0, TRUE, FALSE, FALSE, FALSE }; D3D11_BLEND_DESC m;
    hr = E_FAIL;
    if (films_connus && charger_mf() && SUCCEEDED(hr = D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, D3D11_CREATE_DEVICE_BGRA_SUPPORT | D3D11_CREATE_DEVICE_VIDEO_SUPPORT, n, 1, D3D11_SDK_VERSION, &app, NULL, &ctx))) {
        ID3D10Multithread *p = NULL; UINT j = 0;                                                   /* le lecteur se sert de la carte depuis ses propres fils */
        if (SUCCEEDED(ID3D11Device_QueryInterface(app, &IID_ID3D10Multithread, (void **)&p))) { ID3D10Multithread_SetMultithreadProtected(p, TRUE); LIBERER(p); if (SUCCEEDED(mf.gerant(&j, &gerant)) && FAILED(IMFDXGIDeviceManager_ResetDevice(gerant, (IUnknown *)app, j))) LIBERER(gerant); }
    }
    if (FAILED(hr)) hr = D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, D3D11_CREATE_DEVICE_BGRA_SUPPORT | (films_connus ? 0 : D3D11_CREATE_DEVICE_SINGLETHREADED), n, 1, D3D11_SDK_VERSION, &app, NULL, &ctx);
    if (FAILED(hr)) { journal(L"Direct3D 11 refusé (%08lx)", hr); return 0; }
    if (SUCCEEDED(ID3D11Device_QueryInterface(app, &IID_IDXGIDevice1, (void **)&x))) { IDXGIDevice1_SetMaximumFrameLatency(x, 1); IDXGIDevice1_SetGPUThreadPriority(x, -7); LIBERER(x); }
    memset(&m, 0, sizeof m); m.RenderTarget[0].BlendEnable = TRUE; m.RenderTarget[0].SrcBlend = m.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE; m.RenderTarget[0].DestBlend = m.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA; m.RenderTarget[0].BlendOp = m.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD; m.RenderTarget[0].RenderTargetWriteMask = 15;
    if (FAILED(hr = ID3D11Device_CreateVertexShader(app, PLEIN, sizeof PLEIN, NULL, &vs_plein)) || FAILED(hr = ID3D11Device_CreateSamplerState(app, &s, &lissage)) ||
        FAILED(hr = ID3D11Device_CreateRasterizerState(app, &r, &trame)) || FAILED(hr = ID3D11Device_CreateBlendState(app, &m, &melange))) { journal(L"Carte graphique inutilisable (%08lx)", hr); fermer_carte(); return 0; }
    return 1;
}
static void fermer_ecran(Ecran *e) { LIBERER(e->vue); LIBERER(e->cible); LIBERER(e->chaine); LIBERER(e->constantes); rendre_scene(e->scene); e->scene = NULL; if (e->fen) { HWND f = e->fen; e->fen = NULL; if (IsWindow(f)) DestroyWindow(f); } }

/* le cadrage « remplir » : l'image couvre l'écran sans se déformer */
static void cadrer(Ecran *e) {
    Scene *s = e->scene; Constantes *c = &e->c; float k, sx, sy, as, x, y; int f, n = 0, t; D3D11_BUFFER_DESC d = { sizeof *c, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0 };
    if (!s) return;
    memset(c, 0, sizeof *c); k = fmaxf((float)e->l / s->largeur, (float)e->h / s->hauteur); sx = e->l / (s->largeur * k); sy = e->h / (s->hauteur * k); as = (float)s->largeur / s->hauteur;
    c->C[0] = sx; c->C[1] = sy; c->C[2] = (1 - sx) * s->pos[0]; c->C[3] = (1 - sy) * s->pos[1]; memcpy(c->Q, s->ciel, 12); memcpy(c->K, s->couleur, 12); c->R[0] = (float)e->l; c->R[1] = (float)e->h; c->V = 1; c->AS = as;
    memcpy(c->F, s->F, 16); memcpy(c->E, s->E, 16); memcpy(c->B, s->B, 16); memcpy(c->G, s->G, 16); memcpy(c->H, s->H, 16);
    x = sx * as; y = sy;
    for (f = 0; f < 3; f++) {
        if (s->grains == 1) t = ((int)ceilf((x + y * .1f) * (30 + f * 26) * s->finesse) + 2) * ((int)ceilf(y * (1.7f + f * .9f) * s->finesse) + 2);
        else if (s->grains == 2) t = ((int)ceilf(x * s->finesse * (1 + f * .5f)) + 2) * ((int)ceilf(y * s->finesse * (1 + f * .5f)) + 2);
        else t = f < 2 ? ((int)ceilf(x * s->finesse * (1 + f * .7f)) + 2) * ((int)ceilf(y * s->finesse * (1 + f * .7f)) + 2) : 0;
        if (t > n) n = t;
    }
    e->nb = s->grains ? n * (s->grains == 3 ? 2 : 3) : 0;
    if (!e->constantes) ID3D11Device_CreateBuffer(app, &d, NULL, &e->constantes);
}
static double periode(const Ecran *e) { const Film *f = e->scene ? e->scene->film : NULL; return 1.0 / (f ? min((double)ips_video, f->ips) : (double)ips); }
static int preparer_ecran(Ecran *e) {
    IDXGIDevice *x = NULL; IDXGIAdapter *a = NULL; IDXGIFactory2 *f = NULL; ID3D11Texture2D *t = NULL; HRESULT hr; RECT r; DXGI_SWAP_CHAIN_DESC1 d; double k;
    int i; GetClientRect(e->fen, &r); e->l = max(64, r.right); e->h = max(64, r.bottom);
    if (eco && (k = sqrt(2.1e6 / ((double)e->l * e->h))) < 1) { e->l = (int)(e->l * k); e->h = (int)(e->h * k); }
    memset(&d, 0, sizeof d); d.Width = e->l; d.Height = e->h; d.Format = DXGI_FORMAT_B8G8R8A8_UNORM; d.SampleDesc.Count = 1; d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT | DXGI_USAGE_SHADER_INPUT; d.BufferCount = 2; d.Scaling = DXGI_SCALING_STRETCH; d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD; d.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
    if (SUCCEEDED(hr = ID3D11Device_QueryInterface(app, &IID_IDXGIDevice, (void **)&x)) && SUCCEEDED(hr = IDXGIDevice_GetAdapter(x, &a)) && SUCCEEDED(hr = IDXGIAdapter_GetParent(a, &IID_IDXGIFactory2, (void **)&f))) {
        hr = IDXGIFactory2_CreateSwapChainForHwnd(f, (IUnknown *)app, e->fen, &d, NULL, NULL, &e->chaine);
        if (FAILED(hr)) { d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL; hr = IDXGIFactory2_CreateSwapChainForHwnd(f, (IUnknown *)app, e->fen, &d, NULL, NULL, &e->chaine); }
        if (FAILED(hr)) { d.SwapEffect = DXGI_SWAP_EFFECT_DISCARD; d.BufferCount = 1; hr = IDXGIFactory2_CreateSwapChainForHwnd(f, (IUnknown *)app, e->fen, &d, NULL, NULL, &e->chaine); }
        IDXGIFactory2_MakeWindowAssociation(f, e->fen, DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_WINDOW_CHANGES);
    }
    if (SUCCEEDED(hr) && SUCCEEDED(hr = IDXGISwapChain1_GetBuffer(e->chaine, 0, &IID_ID3D11Texture2D, (void **)&t))) hr = ID3D11Device_CreateRenderTargetView(app, (ID3D11Resource *)t, NULL, &e->cible);
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateShaderResourceView(app, (ID3D11Resource *)t, NULL, &e->vue);
    LIBERER(t); LIBERER(f); LIBERER(a); LIBERER(x);
    if (FAILED(hr)) { journal(L"Écran %d : image refusée (%08lx)", (int)(e - ecrans) + 1, hr); return 0; }
    if ((e->scene = prendre_scene(e->cle, min(e->l, e->h)))) wcscpy(e->cle, e->scene->cle);
    for (i = 0; !e->scene && i < nb_scenes; i++) { wcscpy(e->cle, scenes[i].cle); e->scene = prendre_scene(e->cle, min(e->l, e->h)); }    /* fond absent ou abîmé : le premier qui marche */
    if (!e->scene) return 0;
    cadrer(e); journal(L"Écran %d : %d x %d, calculé en %d x %d, fond « %ls »", (int)(e - ecrans) + 1, (int)(e->r.right - e->r.left), (int)(e->r.bottom - e->r.top), e->l, e->h, e->scene->nom);
    return 1;
}
static void dessiner(Ecran *e) {
    Scene *s = e->scene; ID3D11SamplerState *l[4] = { lissage, lissage, lissage, lissage }; D3D11_VIEWPORT v = { 0, 0, (float)e->l, (float)e->h, 0, 1 }; ID3D11ShaderResourceView *t[4]; static const float nul[4];
    if (!s || !e->cible || !e->constantes) return;
    e->c.T = (float)temps;
    if (s->film) { Constantes c = e->c; float x = (float)s->largeur / max(1, s->film->tl), y = (float)s->hauteur / max(1, s->film->th); c.C[0] *= x; c.C[2] *= x; c.C[1] *= y; c.C[3] *= y; c.Q[0] = (float)s->film->plein; c.Q[1] = (float)s->film->vieux; ID3D11DeviceContext_UpdateSubresource(ctx, (ID3D11Resource *)e->constantes, 0, NULL, &c, 0, 0); }
    else ID3D11DeviceContext_UpdateSubresource(ctx, (ID3D11Resource *)e->constantes, 0, NULL, &e->c, 0, 0);
    ID3D11DeviceContext_PSSetSamplers(ctx, 0, 4, l); ID3D11DeviceContext_RSSetState(ctx, trame);
    ID3D11DeviceContext_OMSetRenderTargets(ctx, 1, &e->cible, NULL); ID3D11DeviceContext_RSSetViewports(ctx, 1, &v); ID3D11DeviceContext_PSSetConstantBuffers(ctx, 0, 1, &e->constantes); ID3D11DeviceContext_VSSetConstantBuffers(ctx, 0, 1, &e->constantes);
    t[0] = NULL; t[1] = s->vues[0]; t[2] = s->vues[1] ? s->vues[1] : s->vues[0]; t[3] = s->vues[2]; if (s->film) { t[0] = s->film->vues[0]; t[1] = s->film->vues[1]; t[2] = t[3] = NULL; }
    ID3D11DeviceContext_PSSetShaderResources(ctx, 0, 4, t);
    ID3D11DeviceContext_OMSetBlendState(ctx, NULL, nul, 0xffffffff); ID3D11DeviceContext_IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST); ID3D11DeviceContext_VSSetShader(ctx, vs_plein, NULL, 0); ID3D11DeviceContext_PSSetShader(ctx, s->ps, NULL, 0); ID3D11DeviceContext_Draw(ctx, 3, 0);
    if (e->nb && s->vs_grains && s->ps_grains) { ID3D11DeviceContext_OMSetBlendState(ctx, melange, nul, 0xffffffff); ID3D11DeviceContext_IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP); ID3D11DeviceContext_VSSetShader(ctx, s->vs_grains, NULL, 0); ID3D11DeviceContext_PSSetShader(ctx, s->ps_grains, NULL, 0); ID3D11DeviceContext_DrawInstanced(ctx, 4, e->nb, 0, 0); }
}

/* ---------- se placer derrière les icônes ---------- */
static BOOL CALLBACK chercher_vue(HWND h, LPARAM p) { HWND v = FindWindowExW(h, NULL, L"SHELLDLL_DefView", NULL); if (v) { ((HWND *)p)[0] = v; ((HWND *)p)[1] = h; return FALSE; } return TRUE; }
static BOOL CALLBACK ajouter_ecran(HMONITOR m, HDC dc, LPRECT r, LPARAM p) {
    MONITORINFO i = { 0 }; Ecran *e = &ecrans[nb_ecrans]; (void)dc; (void)r; (void)p; i.cbSize = sizeof i;
    if (nb_ecrans >= MAX_ECRANS || !GetMonitorInfoW(m, &i)) return TRUE;
    memset(e, 0, sizeof *e); e->r = i.rcMonitor; e->principal = !!(i.dwFlags & MONITORINFOF_PRIMARY); nb_ecrans++; return TRUE;
}
static int placer(void) {
    int i, x = GetSystemMetrics(SM_XVIRTUALSCREEN), y = GetSystemMetrics(SM_YVIRTUALSCREEN), w = GetSystemMetrics(SM_CXVIRTUALSCREEN), h = GetSystemMetrics(SM_CYVIRTUALSCREEN); HINSTANCE in = GetModuleHandleW(NULL); POINT o = { x, y };
    nb_ecrans = 0;
    if (mode_fenetre) { Ecran *e = &ecrans[0]; RECT r; memset(e, 0, sizeof *e); GetClientRect(fen_essai, &r); e->r = r; e->principal = 1; nb_ecrans = 1; fen_hote = fen_essai; x = y = 0; }
    else {
        HWND pro = FindWindowW(L"Progman", NULL), vue[2] = { 0 }, parent = pro; DWORD_PTR rep; int sureleve;
        if (!pro) { journal(L"Bureau de Windows introuvable (pas de Progman) : impossible de se placer"); return 0; }
        SendMessageTimeoutW(pro, 0x052C, 0xD, 1, SMTO_NORMAL, 1000, &rep);       /* demande à Windows de préparer la couche du fond */
        sureleve = (GetWindowLongPtrW(pro, GWL_EXSTYLE) & WS_EX_NOREDIRECTIONBITMAP) != 0;
        EnumWindows(chercher_vue, (LPARAM)vue);
        if (!vue[0]) { journal(L"Icônes du bureau introuvables (pas de SHELLDLL_DefView) : impossible de se placer"); return 0; }
        if (!sureleve && vue[1] != pro) { HWND w2 = FindWindowExW(NULL, vue[1], L"WorkerW", NULL); if (w2) parent = w2; }
        fen_hote = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | (sureleve ? WS_EX_LAYERED : 0), NOM, L"", WS_POPUP | WS_DISABLED, x, y, w, h, NULL, NULL, in, NULL);
        if (!fen_hote) { journal(L"Fenêtre de fond refusée (%lu)", GetLastError()); return 0; }
        if (sureleve) SetLayeredWindowAttributes(fen_hote, 0, 255, LWA_ALPHA);
        SetWindowLongPtrW(fen_hote, GWL_STYLE, WS_CHILD | WS_DISABLED | WS_CLIPCHILDREN);
        if (!SetParent(fen_hote, parent)) { journal(L"Windows refuse la place derrière les icônes (%lu)", GetLastError()); DestroyWindow(fen_hote); fen_hote = NULL; return 0; }
        /* si les icônes sont dans la même fenêtre que nous, on se range juste en dessous d'elles, jamais par-dessus */
        ScreenToClient(parent, &o); if (!SetWindowPos(fen_hote, vue[1] == parent ? vue[0] : HWND_TOP, o.x, o.y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW)) { journal(L"Fenêtre de fond impossible à afficher (%lu)", GetLastError()); return 0; }
        journal(L"Placé derrière les icônes (%ls)", sureleve ? L"bureau de Windows 11 24H2 et plus" : L"bureau classique");
        EnumDisplayMonitors(NULL, NULL, ajouter_ecran, 0);
        if (!nb_ecrans) { journal(L"Aucun écran trouvé"); return 0; }
        for (i = 1; i < nb_ecrans; i++) if (ecrans[i].principal) { Ecran t = ecrans[0]; ecrans[0] = ecrans[i]; ecrans[i] = t; }
    }
    for (i = 0; i < nb_ecrans; i++) {
        Ecran *e = &ecrans[i]; wcscpy(e->cle, choix[i][0] ? choix[i] : choix[0][0] ? choix[0] : L"cerisiers");
        e->fen = CreateWindowExW(WS_EX_NOPARENTNOTIFY, NOM, L"", WS_CHILD | WS_VISIBLE | WS_DISABLED, e->r.left - x, e->r.top - y, e->r.right - e->r.left, e->r.bottom - e->r.top, fen_hote, NULL, in, NULL);
        if (!e->fen) { journal(L"Écran %d : fenêtre refusée (%lu)", i + 1, GetLastError()); return 0; }
        if (!preparer_ecran(e)) return 0;
    }
    return nb_ecrans > 0;
}
static void retirer(void) { int i; fermer_interface(); if (ctx) ID3D11DeviceContext_ClearState(ctx); for (i = 0; i < nb_ecrans; i++) fermer_ecran(&ecrans[i]); nb_ecrans = 0; if (ctx) ID3D11DeviceContext_Flush(ctx); if (fen_hote && !mode_fenetre) { HWND f = fen_hote; fen_hote = NULL; if (IsWindow(f)) DestroyWindow(f); } }

/* ---------- savoir se taire ---------- */
static BOOL CALLBACK couvre(HWND h, LPARAM p) {
    int i, cache = 0; MONITORINFO m = { 0 }; (void)p; m.cbSize = sizeof m;
    if (!IsWindowVisible(h) || IsIconic(h) || !IsZoomed(h)) return TRUE;
    DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cache, sizeof cache); if (cache) return TRUE;
    if (GetWindowLongPtrW(h, GWL_EXSTYLE) & WS_EX_LAYERED) { BYTE al = 255; DWORD f = 0; if (GetLayeredWindowAttributes(h, NULL, &al, &f) && (f & LWA_ALPHA) && al < 255) return TRUE; }
    if (!GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &m)) return TRUE;
    for (i = 0; i < nb_ecrans; i++) if (EqualRect(&ecrans[i].r, &m.rcMonitor)) ecrans[i].cache = 1;
    return TRUE;
}
static int plein_ecran(void) {     /* un jeu ou un film occupe tout un écran */
    HWND f = GetForegroundWindow(); wchar_t c[64] = L""; RECT r; MONITORINFO m = { 0 }; m.cbSize = sizeof m;
    if (!f || f == GetShellWindow() || f == GetDesktopWindow()) return 0;
    GetClassNameW(f, c, 63); if (!wcscmp(c, L"WorkerW") || !wcscmp(c, L"Progman") || !wcscmp(c, L"Shell_TrayWnd") || !wcscmp(c, L"XamlExplorerHostIslandWindow") || !wcscmp(c, L"Windows.UI.Core.CoreWindow")) return 0;
    /* une fenêtre agrandie ordinaire déborde aussi d'un écran sans barre des tâches : « couvre » la traite écran par écran */
    if (IsZoomed(f) && (GetWindowLongPtrW(f, GWL_STYLE) & WS_CAPTION) == WS_CAPTION) return 0;
    if (!GetWindowRect(f, &r) || !GetMonitorInfoW(MonitorFromWindow(f, MONITOR_DEFAULTTONEAREST), &m)) return 0;
    return r.left <= m.rcMonitor.left && r.top <= m.rcMonitor.top && r.right >= m.rcMonitor.right && r.bottom >= m.rcMonitor.bottom;
}
static const wchar_t *raison_pause(void) {
    QUERY_USER_NOTIFICATION_STATE q; LASTINPUTINFO l = { 0 }; SYSTEM_POWER_STATUS p; int i, n = 0; l.cbSize = sizeof l;
    if (pause_voulue) return L"pause demandée";
    if (mode_fenetre || essai) return NULL;
    if (ecran_eteint) return L"écran éteint";
    if (SUCCEEDED(SHQueryUserNotificationState(&q))) { if (q == QUNS_NOT_PRESENT) return L"session verrouillée"; if (q == QUNS_RUNNING_D3D_FULL_SCREEN || q == QUNS_PRESENTATION_MODE) return L"jeu en plein écran"; }
    if (plein_ecran()) return L"jeu ou film en plein écran";
    if (sommeil && GetLastInputInfo(&l) && GetTickCount() - l.dwTime > (DWORD)sommeil * 1000) return L"personne devant le PC";
    if (GetSystemPowerStatus(&p) && p.SystemStatusFlag) return L"économiseur de batterie";
    for (i = 0; i < nb_ecrans; i++) ecrans[i].cache = 0;
    EnumWindows(couvre, 0); for (i = 0; i < nb_ecrans; i++) n += ecrans[i].cache;
    return n && n == nb_ecrans ? L"bureau entièrement caché" : NULL;
}

/* ---------- réglages et icône près de l'horloge ---------- */
static void avec_barre(int v), avec_gadgets(int v), avec_paroles(int v), avec_chat(int v), sans_les_icones(int v), a_la_taille(int v);
static void lire_reglages(void) {
    wchar_t ch[MAX_PATH]; char *d, *l; chemin(ch, L"%ls\\reglages.txt", dossier); if (!(d = lire(ch, NULL))) return;
    for (l = strtok(d, "\r\n"); l; l = strtok(NULL, "\r\n")) { int i, v; char s[40]; wchar_t w[40] = { 0 }; if (sscanf(l, "ecran%d = %31s", &i, s) == 2 && i >= 1 && i <= MAX_ECRANS) { MultiByteToWideChar(CP_UTF8, 0, s, -1, w, 32); if (nom_valide(w)) wcscpy(choix[i - 1], w); } else if (sscanf(l, "ips = %d", &v) == 1 && v >= 5 && v <= 60) ips = v; else if (sscanf(l, "barre = %d", &v) == 1) avec_barre(v); else if (sscanf(l, "gadgets = %d", &v) == 1) avec_gadgets(v); else if (sscanf(l, "taille = %d", &v) == 1) a_la_taille(v); else if (sscanf(l, "paroles = %d", &v) == 1) avec_paroles(v); else if (sscanf(l, "chat = %d", &v) == 1) avec_chat(v); else if (sscanf(l, "sans_icones = %d", &v) == 1) sans_les_icones(v); else if (sscanf(l, "ips_video = %d", &v) == 1 && v >= 5 && v <= 60) ips_video = v; else if (sscanf(l, "sommeil = %d", &v) == 1 && v >= 0) sommeil = v; else if (sscanf(l, "eco = %d", &v) == 1) eco = !!v; }
    HeapFree(GetProcessHeap(), 0, d);
}
static int barre_voulue(void), gadgets_voulus(void), taille_voulue(void), paroles_voulues(void), chat_voulu(void), icones_cachees(void);
static void garder_reglages(void) {
    wchar_t ch[MAX_PATH]; char t[900]; int i, n = 0; HANDLE h; DWORD e; if (mode_fenetre || essai) return;
    n += sprintf(t + n, "# Réglages de CYBEROS Fond. Un fond par écran, écran principal d'abord.\r\n"); for (i = 0; i < MAX_ECRANS; i++) if (choix[i][0]) n += sprintf(t + n, "ecran%d = %ls\r\n", i + 1, choix[i]);
    n += sprintf(t + n, "ips = %d\r\nips_video = %d\r\nsommeil = %d\r\neco = %d\r\nbarre = %d\r\ngadgets = %d\r\ntaille = %d\r\nparoles = %d\r\nchat = %d\r\nsans_icones = %d\r\n", ips, ips_video, sommeil, eco, barre_voulue(), gadgets_voulus(), taille_voulue(), paroles_voulues(), chat_voulu(), icones_cachees());
    chemin(ch, L"%ls\\reglages.txt", dossier); h = CreateFileW(ch, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL); if (h != INVALID_HANDLE_VALUE) { WriteFile(h, t, n, &e, NULL); CloseHandle(h); }
}
static void changer(int ec, const wchar_t *cle) { Ecran *e = &ecrans[ec]; Scene *a = e->scene, *n; if (!(n = prendre_scene(cle, min(e->l, e->h)))) return; e->scene = n; rendre_scene(a); wcscpy(e->cle, cle); cadrer(e); peindre = 1;
    for (ec = 0; ec < nb_ecrans; ec++) wcscpy(choix[ec], ecrans[ec].cle);      /* sinon un écran sans choix prendrait celui du premier */
    garder_reglages(); }
/* « Ajouter un fond… » : la fenêtre de Windows pour choisir des fichiers, dans un fil à part pour que l'image continue de bouger.
   Chaque fichier est copié dans mes-fonds. Un fichier du même nom n'est jamais remplacé : la copie prend un numéro. */
static volatile LONG choix_ouvert;
static int meme_taille(const wchar_t *a, const wchar_t *b) { WIN32_FILE_ATTRIBUTE_DATA x, y; return GetFileAttributesExW(a, GetFileExInfoStandard, &x) && GetFileAttributesExW(b, GetFileExInfoStandard, &y) && x.nFileSizeLow == y.nFileSizeLow && x.nFileSizeHigh == y.nFileSizeHigh && !CompareFileTime(&x.ftLastWriteTime, &y.ftLastWriteTime); }
static wchar_t *importer(const wchar_t *src) {
    wchar_t ch[MAX_PATH], base[MAX_PATH], *nom = wcsrchr(src, L'\\'), *p, *bon; int i;
    if (!nom || !genre_de(src) || wcslen(nom) > 150) return NULL;
    chemin(ch, L"%ls\\mes-fonds", dossier); CreateDirectoryW(ch, NULL); wcscpy(base, nom + 1); p = wcsrchr(base, L'.'); *p++ = 0;
    for (i = 1; i < 100; i++) {
        if (i == 1) chemin(ch, L"%ls\\mes-fonds\\%ls.%ls", dossier, base, p); else chemin(ch, L"%ls\\mes-fonds\\%ls (%d).%ls", dossier, base, i, p);
        if (_wcsicmp(ch, src) && !meme_taille(src, ch) && !CopyFileW(src, ch, TRUE)) { if (GetLastError() == ERROR_FILE_EXISTS) continue; journal(L"Copie impossible : %ls (erreur %lu)", nom + 1, GetLastError()); return NULL; }
        if ((bon = HeapAlloc(GetProcessHeap(), 0, (wcslen(ch) + 1) * sizeof *ch))) wcscpy(bon, ch);
        return bon;
    }
    return NULL;
}
static DWORD WINAPI choisir_fichiers(void *ecran) {
    wchar_t filtre[200] = L""; COMDLG_FILTERSPEC spec = { L"Vidéos, images et fonds animés", filtre }; IFileOpenDialog *d = NULL; IShellItem *x = NULL; IShellItemArray *l = NULL; DWORD i, n = 0; wchar_t *src, *bon = NULL, *q; HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    for (i = 0; i < sizeof TYPES / sizeof *TYPES; i++) { if (i) wcscat(filtre, L";"); wcscat(filtre, L"*"); wcscat(filtre, TYPES[i].t); }
    if (SUCCEEDED(CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, &IID_IFileOpenDialog, (void **)&d))) {
        IFileOpenDialog_SetOptions(d, FOS_ALLOWMULTISELECT | FOS_FILEMUSTEXIST | FOS_FORCEFILESYSTEM | FOS_DONTADDTORECENT); IFileOpenDialog_SetFileTypes(d, 1, &spec); IFileOpenDialog_SetTitle(d, L"Ajouter un fond"); IFileOpenDialog_SetOkButtonLabel(d, L"Ajouter");
        if (SUCCEEDED(SHGetKnownFolderItem(&FOLDERID_Downloads, KF_FLAG_DEFAULT, NULL, &IID_IShellItem, (void **)&x))) { IFileOpenDialog_SetDefaultFolder(d, x); LIBERER(x); }
        if (SUCCEEDED(IFileOpenDialog_Show(d, NULL)) && SUCCEEDED(IFileOpenDialog_GetResults(d, &l)) && SUCCEEDED(IShellItemArray_GetCount(l, &n)))
            for (i = 0; i < n && i < 40; i++) if (SUCCEEDED(IShellItemArray_GetItemAt(l, i, &x))) { if (SUCCEEDED(IShellItem_GetDisplayName(x, SIGDN_FILESYSPATH, &src))) { if ((q = importer(src))) { if (bon) HeapFree(GetProcessHeap(), 0, bon); bon = q; } CoTaskMemFree(src); } LIBERER(x); }
    }
    LIBERER(l); LIBERER(d); if (SUCCEEDED(hr)) CoUninitialize();
    if (bon && !PostMessageW(fen_base, WM_AJOUT, (WPARAM)(INT_PTR)ecran, (LPARAM)bon)) HeapFree(GetProcessHeap(), 0, bon);
    InterlockedExchange(&choix_ouvert, 0); return 0;
}
static void ajouter(int ec) { HANDLE h; if (InterlockedExchange(&choix_ouvert, 1)) return; h = CreateThread(NULL, 0, choisir_fichiers, (void *)(INT_PTR)ec, 0, NULL); if (h) CloseHandle(h); else choix_ouvert = 0; }
/* un fichier vient d'arriver dans mes-fonds : il devient le fond de l'écran choisi, ou on dit pourquoi il ne peut pas */
static wchar_t attendu[32], precedent[32]; static int attendu_ec = -1;
static void prevenir(const wchar_t *t) { journal(L"%ls", t); if (!icone.cbSize) return; wcscpy(icone.szInfoTitle, NOM); wcsncpy(icone.szInfo, t, 255); icone.dwInfoFlags = NIIF_INFO; icone.uFlags |= NIF_INFO; Shell_NotifyIconW(NIM_MODIFY, &icone); icone.uFlags &= ~NIF_INFO; }
static void verifier_ajout(void) { int ec = attendu_ec; attendu_ec = -1; if (ec < 0 || ec >= nb_ecrans || !wcscmp(ecrans[ec].cle, attendu)) return; changer(ec, precedent); prevenir(L"Windows ne sait pas lire ce fichier. Essaie une vidéo .mp4 (H.264) ou une image .jpg."); }
static void montrer_fichier(int ec, const wchar_t *fichier) {
    int i, k, avant = films_connus; lister_mes_fonds();
    for (i = 0; i < nb_scenes; i++) if (scenes[i].genre && !_wcsicmp(scenes[i].fichier, fichier)) break;
    if (i == nb_scenes || ec < 0 || ec >= nb_ecrans) return;
    attendu_ec = ec; wcscpy(attendu, scenes[i].cle); wcscpy(precedent, ecrans[ec].cle);
    if (!avant && films_connus) { for (k = 0; k < nb_ecrans; k++) wcscpy(choix[k], ecrans[k].cle); wcscpy(choix[ec], attendu); garder_reglages(); refaire = 3; }      /* première vidéo : rouvrir la carte graphique avec le décodage, puis l'afficher */
    else { changer(ec, attendu); verifier_ajout(); }
}
#include "encre.c"
#include "verre.c"
#include "barre.c"
#include "musique.c"
#include "gadgets.c"
static void avec_barre(int v) { barre = v != 0; }
static void avec_gadgets(int v) { gadgets = max(0, min(v, MAX_ECRANS)); }
static void avec_paroles(int v) { paroles = v != 0; }
static void avec_chat(int v) { chat = v != 0; }
static void sans_les_icones(int v) { sans_icones = v != 0; }
static int icones_cachees(void) { return sans_icones; }
static int paroles_voulues(void) { return paroles; }
static int chat_voulu(void) { return chat; }
static void a_la_taille(int v) { taille_interface = max(70, min(400, v)); }
static int barre_voulue(void) { return barre; }
static int gadgets_voulus(void) { return gadgets; }
static int taille_voulue(void) { return taille_interface; }
static void menu(HWND f) {
    HMENU m = CreatePopupMenu(), s; POINT p; int i, j, r, avant = films_connus; wchar_t t[MAX_PATH]; static const int V[] = { 10, 15, 30 }, TAILLES[] = { 85, 100, 115, 130 };
    lister_mes_fonds();
    for (i = 0; i < nb_ecrans; i++) { s = CreatePopupMenu(); for (j = 0; j < nb_scenes; j++) { if (j && scenes[j].genre && !scenes[j - 1].genre) AppendMenuW(s, MF_SEPARATOR, 0, NULL); AppendMenuW(s, MF_STRING | (wcscmp(scenes[j].cle, ecrans[i].cle) ? 0 : MF_CHECKED), 1000 + i * 100 + j, scenes[j].nom); } AppendMenuW(s, MF_SEPARATOR, 0, NULL); AppendMenuW(s, MF_STRING, 1000 + i * 100 + AJOUTER, L"Ajouter un fond…"); _snwprintf(t, 119, L"Fond de l’écran %d (%d x %d)", i + 1, (int)(ecrans[i].r.right - ecrans[i].r.left), (int)(ecrans[i].r.bottom - ecrans[i].r.top)); AppendMenuW(m, MF_POPUP, (UINT_PTR)s, t); }
    AppendMenuW(m, MF_STRING, 24, L"Ouvrir le dossier de mes fonds"); chemin(t, L"%ls\\animateur\\index.html", dossier); if (GetFileAttributesW(t) != INVALID_FILE_ATTRIBUTES) AppendMenuW(m, MF_STRING, 25, L"Animer une image");
    s = CreatePopupMenu(); for (i = 0; i < 3; i++) { _snwprintf(t, 119, L"Fonds dessinés : %d images par seconde", V[i]); AppendMenuW(s, MF_STRING | (ips == V[i] ? MF_CHECKED : 0), 10 + i, t); } AppendMenuW(s, MF_SEPARATOR, 0, NULL); for (i = 1; i < 3; i++) { _snwprintf(t, 119, L"Vidéos : %d images par seconde", V[i]); AppendMenuW(s, MF_STRING | (ips_video == V[i] ? MF_CHECKED : 0), 13 + i, t); } AppendMenuW(m, MF_POPUP, (UINT_PTR)s, L"Fluidité");
    s = CreatePopupMenu(); AppendMenuW(s, MF_STRING | (barre ? MF_CHECKED : 0), 26, L"Barre CYBEROS à la place de celle de Windows"); if (nb_ecrans < 2) AppendMenuW(s, MF_STRING | (gadgets ? MF_CHECKED : 0), 27, L"Gadgets sur le bureau"); else for (i = 0; i < nb_ecrans; i++) { _snwprintf(t, 119, L"Gadgets sur l’écran %d (%d x %d)", i + 1, (int)(ecrans[i].r.right - ecrans[i].r.left), (int)(ecrans[i].r.bottom - ecrans[i].r.top)); AppendMenuW(s, MF_STRING | (gadgets_ouverts && ecran_g == i ? MF_CHECKED : 0), 40 + i, t); } AppendMenuW(s, MF_STRING | (sans_icones ? MF_CHECKED : 0), 30, L"Cacher les icônes du bureau"); AppendMenuW(s, MF_STRING | (chat ? MF_CHECKED : 0), 28, L"Chat sur la barre"); AppendMenuW(s, MF_STRING | (paroles ? MF_CHECKED : 0), 29, L"Paroles des chansons (par LRCLIB)");
    AppendMenuW(s, MF_SEPARATOR, 0, NULL); for (i = 0; i < 4; i++) { _snwprintf(t, 119, L"Taille : %d %%", TAILLES[i]); AppendMenuW(s, MF_STRING | (taille_interface == TAILLES[i] ? MF_CHECKED : 0), 31 + i, t); } AppendMenuW(s, MF_SEPARATOR, 0, NULL);
    for (i = 0; i < NB_GADGETS; i++) AppendMenuW(s, MF_STRING | (cartes[i].montre ? MF_CHECKED : 0) | (gadgets ? 0 : MF_GRAYED), 100 + i, cartes[i].nom);
    AppendMenuW(m, MF_POPUP, (UINT_PTR)s, L"Barre et gadgets");
    AppendMenuW(m, MF_STRING | (eco ? MF_CHECKED : 0), 20, L"Image allégée sur les grands écrans"); AppendMenuW(m, MF_STRING | (sommeil ? MF_CHECKED : 0), 21, L"S’endormir après 2 minutes"); AppendMenuW(m, MF_STRING | (pause_voulue ? MF_CHECKED : 0), 22, L"Pause"); AppendMenuW(m, MF_SEPARATOR, 0, NULL); AppendMenuW(m, MF_STRING, 23, L"Quitter");
    GetCursorPos(&p); SetForegroundWindow(f); r = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, f, NULL); PostMessageW(f, WM_NULL, 0, 0); DestroyMenu(m);
    if (r >= 1000) { i = (r - 1000) / 100; j = (r - 1000) % 100; if (j == AJOUTER) ajouter(i); else if (i < nb_ecrans && j < nb_scenes) { changer(i, scenes[j].cle); photos_lues = 0; cartes[PHOTOS].sale = 1; } }
    else if (r >= 100 && r < 100 + NB_GADGETS) { cartes[r - 100].montre ^= 1; garder_gadgets(); ranger_souris(&cartes[r - 100]); cartes[r - 100].sale = 1; a_voir |= 1; if (cartes[MUSIQUE].montre || cartes[ENCOCHE].montre) ouvrir_musique(); }
    else if (r >= 10 && r < 13) ips = V[r - 10]; else if (r == 14 || r == 15) ips_video = V[r - 13];
    else if (r == 25) { chemin(t, L"%ls\\animateur\\index.html", dossier); ShellExecuteW(NULL, L"open", t, NULL, NULL, SW_SHOWNORMAL); }
    else if (r == 24) { chemin(t, L"%ls\\mes-fonds", dossier); CreateDirectoryW(t, NULL); ShellExecuteW(NULL, L"open", t, NULL, NULL, SW_SHOWNORMAL); }
    else if (r == 20) { eco = !eco; refaire = 1; } else if (r == 21) sommeil = sommeil ? 0 : 120; else if (r == 22) pause_voulue = !pause_voulue; else if (r == 23) PostQuitMessage(0); else if ((r >= 26 && r < 35) || (r >= 40 && r < 40 + MAX_ECRANS)) { j = gadgets_ouverts && ecran_g == r - 40; fermer_interface(); if (r == 26) barre = !barre; else if (r >= 40) gadgets = j ? 0 : r - 39; else if (r == 27) gadgets = !gadgets; else if (r == 28) chat = !chat; else if (r == 29) paroles = !paroles; else if (r == 30) sans_icones = !sans_icones; else taille_interface = TAILLES[r - 31]; ouvrir_interface(); peindre = 1; }
    if (r && (r < 22 || (r >= 26 && r < 100))) garder_reglages();
    if (!avant && films_connus) refaire = 3;      /* première vidéo : il faut rouvrir la carte graphique avec le décodage */
}
static LRESULT CALLBACK fenetre(HWND f, UINT m, WPARAM w, LPARAM l) {
    if (f == fen_base) {
        if (m == msg_coque && msg_coque) { inventaire_du = 1; return 0; }      /* une fenêtre s'ouvre, se ferme ou passe devant */
        if (m == msg_barre && msg_barre) { if (icone.cbSize) Shell_NotifyIconW(NIM_ADD, &icone); refaire = 2; return 0; }
        switch (m) {
        case WM_ICONE: if (LOWORD(l) == WM_RBUTTONUP || LOWORD(l) == WM_LBUTTONUP || LOWORD(l) == WM_CONTEXTMENU) menu(f); return 0;
        case WM_MUSIQUE: recevoir_musique(); return 0;
        case WM_APPBARRE: prevenir(L"Windows n’a pas pu ouvrir cette appli. Vérifie sa ligne dans barre.txt."); return 0;
        case WM_FERMER: case WM_CLOSE: PostQuitMessage(0); return 0;
        case WM_AJOUT: if (l) { montrer_fichier((int)w, (wchar_t *)l); HeapFree(GetProcessHeap(), 0, (void *)l); } return 0;
        case WM_ENDSESSION: if (w) PostQuitMessage(0); return 0;
        case WM_DISPLAYCHANGE: refaire = 1; return 0;
        case WM_POWERBROADCAST: if (w == PBT_POWERSETTINGCHANGE) { POWERBROADCAST_SETTING *s = (POWERBROADCAST_SETTING *)l; if (IsEqualGUID(&s->PowerSetting, &GUID_CONSOLE_DISPLAY_STATE)) ecran_eteint = !s->Data[0]; } return TRUE;
        }
    }
    if (f == fen_essai && m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    if (f == fen_essai && m == WM_MOUSEMOVE) { survoler_essai((short)LOWORD(l), (short)HIWORD(l)); return 0; }      /* dans la fenêtre d'essai, la barre réagit aussi */
    if (m == WM_NCHITTEST && f != fen_essai && f != fen_base) return HTTRANSPARENT;
    if (m == WM_ERASEBKGND) return 1;
    return DefWindowProcW(f, m, w, l);
}

/* ---------- mesures ---------- */
static void chrono_debut(int i) { D3D11_QUERY_DESC q = { D3D11_QUERY_TIMESTAMP_DISJOINT, 0 }; Chrono *c = &chronos[i]; if (!c->d) { ID3D11Device_CreateQuery(app, &q, &c->d); q.Query = D3D11_QUERY_TIMESTAMP; ID3D11Device_CreateQuery(app, &q, &c->a); ID3D11Device_CreateQuery(app, &q, &c->b); } if (!c->d || !c->a || !c->b) return; ID3D11DeviceContext_Begin(ctx, (ID3D11Asynchronous *)c->d); ID3D11DeviceContext_End(ctx, (ID3D11Asynchronous *)c->a); c->occupe = 1; }
static void chrono_fin(int i) { Chrono *c = &chronos[i]; if (c->occupe) { ID3D11DeviceContext_End(ctx, (ID3D11Asynchronous *)c->b); ID3D11DeviceContext_End(ctx, (ID3D11Asynchronous *)c->d); c->occupe = 2; } }
static void chrono_lire(int i) { Chrono *c = &chronos[i]; D3D11_QUERY_DATA_TIMESTAMP_DISJOINT d; UINT64 a, b; if (c->occupe != 2) return; if (ID3D11DeviceContext_GetData(ctx, (ID3D11Asynchronous *)c->d, &d, sizeof d, 0) == S_OK && ID3D11DeviceContext_GetData(ctx, (ID3D11Asynchronous *)c->a, &a, 8, 0) == S_OK && ID3D11DeviceContext_GetData(ctx, (ID3D11Asynchronous *)c->b, &b, 8, 0) == S_OK) { if (!d.Disjoint && d.Frequency) { gpu_ms += 1000.0 * (double)(b - a) / (double)d.Frequency; gpu_n++; } c->occupe = 0; } }
static double cpu_s(void) { FILETIME a, b, k, u; ULARGE_INTEGER x, y; GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &u); x.LowPart = k.dwLowDateTime; x.HighPart = k.dwHighDateTime; y.LowPart = u.dwLowDateTime; y.HighPart = u.dwHighDateTime; return (double)(x.QuadPart + y.QuadPart) / 1e7; }
/* --image : ce que le moteur vient de dessiner, enregistré en PNG. Rien n'est copié de l'écran lui-même */
static int enregistrer_image(const Ecran *e) {
    ID3D11Texture2D *t = NULL, *c = NULL; D3D11_TEXTURE2D_DESC d; D3D11_MAPPED_SUBRESOURCE m; IWICStream *f = NULL; IWICBitmapEncoder *n = NULL; IWICBitmapFrameEncode *i = NULL; IWICBitmap *b = NULL; IWICFormatConverter *k = NULL; int ok = 0;
    if (FAILED(IDXGISwapChain1_GetBuffer(e->chaine, 0, &IID_ID3D11Texture2D, (void **)&t))) return 0;
    ID3D11Texture2D_GetDesc(t, &d); d.Usage = D3D11_USAGE_STAGING; d.BindFlags = d.MiscFlags = 0; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    if (SUCCEEDED(ID3D11Device_CreateTexture2D(app, &d, NULL, &c))) {
        ID3D11DeviceContext_CopyResource(ctx, (ID3D11Resource *)c, (ID3D11Resource *)t);
        if (SUCCEEDED(ID3D11DeviceContext_Map(ctx, (ID3D11Resource *)c, 0, D3D11_MAP_READ, 0, &m))) {
            ok = SUCCEEDED(IWICImagingFactory_CreateBitmapFromMemory(wic, d.Width, d.Height, &GUID_WICPixelFormat32bppBGR, m.RowPitch, m.RowPitch * d.Height, m.pData, &b)) && SUCCEEDED(IWICImagingFactory_CreateFormatConverter(wic, &k)) && SUCCEEDED(IWICFormatConverter_Initialize(k, (IWICBitmapSource *)b, &GUID_WICPixelFormat24bppBGR, WICBitmapDitherTypeNone, NULL, 0, WICBitmapPaletteTypeCustom)) &&
                SUCCEEDED(IWICImagingFactory_CreateStream(wic, &f)) && SUCCEEDED(IWICStream_InitializeFromFilename(f, sortie_image, GENERIC_WRITE)) && SUCCEEDED(IWICImagingFactory_CreateEncoder(wic, &GUID_ContainerFormatPng, NULL, &n)) && SUCCEEDED(IWICBitmapEncoder_Initialize(n, (IStream *)f, WICBitmapEncoderNoCache)) &&
                SUCCEEDED(IWICBitmapEncoder_CreateNewFrame(n, &i, NULL)) && SUCCEEDED(IWICBitmapFrameEncode_Initialize(i, NULL)) && SUCCEEDED(IWICBitmapFrameEncode_WriteSource(i, (IWICBitmapSource *)k, NULL)) && SUCCEEDED(IWICBitmapFrameEncode_Commit(i)) && SUCCEEDED(IWICBitmapEncoder_Commit(n));
            ID3D11DeviceContext_Unmap(ctx, (ID3D11Resource *)c, 0);
        }
    }
    LIBERER(i); LIBERER(n); LIBERER(f); LIBERER(k); LIBERER(b); LIBERER(c); LIBERER(t); journal(ok ? L"Image enregistrée : %ls" : L"Image impossible à enregistrer : %ls", sortie_image); return ok;
}
static void ecrire_mesures(double duree, int images, double cpu) {
    wchar_t ch[MAX_PATH]; char t[1500], carte[400] = ""; int n = 0, i; HANDLE h; DWORD e; PROCESS_MEMORY_COUNTERS_EX m = { 0 }; IDXGIDevice *x = NULL; IDXGIAdapter *a = NULL; DXGI_ADAPTER_DESC d; double g = gpu_n ? gpu_ms / gpu_n : 0;
    memset(&d, 0, sizeof d); ID3D11Device_QueryInterface(app, &IID_IDXGIDevice, (void **)&x); if (x) { IDXGIDevice_GetAdapter(x, &a); if (a) IDXGIAdapter_GetDesc(a, &d); } LIBERER(a); LIBERER(x);
    m.cb = sizeof m; GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS *)&m, sizeof m);
    WideCharToMultiByte(CP_UTF8, 0, d.Description, -1, carte, sizeof carte - 1, NULL, NULL);     /* « %ls » perdrait le ™ et les accents */
    n += sprintf(t + n, "Carte graphique : %s\r\nDurée : %.1f s\r\n", carte, duree);
    for (i = 0; i < nb_ecrans; i++) n += sprintf(t + n, "Écran %d : %ls, calculé en %d x %d\r\n", i + 1, ecrans[i].cle, ecrans[i].l, ecrans[i].h);
    n += sprintf(t + n, "Images par seconde : %.1f\r\nCarte graphique par image : %.3f ms (%d mesures), soit %.2f %% de son temps\r\nProcesseur : %.2f %% d'un coeur\r\nMémoire privée : %.1f Mo\r\n", images / duree, g, gpu_n, g * images / duree / 10, 100 * cpu / duree, m.PrivateUsage / 1048576.0);
    chemin(ch, L"%ls\\mesures.txt", dossier); h = CreateFileW(ch, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL); if (h != INVALID_HANDLE_VALUE) { WriteFile(h, t, n, &e, NULL); CloseHandle(h); }
}

/* ---------- boucle ---------- */
int WINAPI wWinMain(HINSTANCE in, HINSTANCE av, PWSTR cmd, int mont) {
    int n, i, arret = 0, garde = 0, images = 0, tour = 0, trim = 0, chauffe, code = 0; LPWSTR *a = CommandLineToArgvW(GetCommandLineW(), &n); WNDCLASSW c; HANDLE verrou = NULL, minuteur; MSG m; double der, debut, cpu0 = 0, suivante, verif = 0, apres; const wchar_t *dort = NULL; HPOWERNOTIFY pn = NULL; (void)av; (void)cmd; (void)mont;
    GetModuleFileNameW(NULL, dossier, MAX_PATH - 1); *wcsrchr(dossier, L'\\') = 0;
    { typedef BOOL (WINAPI *F)(HANDLE); F f = (F)(void *)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDpiAwarenessContext"); if (f) f((HANDLE)DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2); }
    lire_reglages();
    for (i = 1; i < n; i++) {
        if (!wcscmp(a[i], L"--arret")) arret = 1; else if (!wcscmp(a[i], L"--barre")) barre = barre_essai = 1; else if (!wcscmp(a[i], L"--gadgets")) gadgets = 1; else if (!wcscmp(a[i], L"--image") && i + 1 < n) { GetFullPathNameW(a[++i], MAX_PATH, sortie_image, NULL); mode_fenetre = barre = gadgets = barre_essai = 1; agrandie = 2; } else if (!wcscmp(a[i], L"--exemple")) gadgets = exemple = 1; else if (!wcscmp(a[i], L"--taille") && i + 1 < n) a_la_taille(_wtoi(a[++i])); else if (!wcscmp(a[i], L"--garde") && i + 1 < n) garde = _wtoi(a[++i]); else if (!wcscmp(a[i], L"--fenetre")) mode_fenetre = 1; else if (!wcscmp(a[i], L"--agrandie")) agrandie = 1; else if (!wcscmp(a[i], L"--pleine")) agrandie = 2; else if (!wcscmp(a[i], L"--ecran") && i + 1 < n) ecran_essai = _wtoi(a[++i]); else if (!wcscmp(a[i], L"--eco")) eco = 1;
        /* jamais « ++i » dans max() ou min() : ce sont des macros, qui l'évalueraient deux fois */
        else if (!wcscmp(a[i], L"--essai") && i + 1 < n) { int v = _wtoi(a[++i]); essai = v < 2 ? 2 : v; }
        else if (!wcscmp(a[i], L"--ips") && i + 1 < n) { int v = _wtoi(a[++i]); if (v >= 5 && v <= 60) ips = v; }
        else if (!wcscmp(a[i], L"--ips-video") && i + 1 < n) { int v = _wtoi(a[++i]); if (v >= 5 && v <= 60) ips_video = v; }
        else if (!wcscmp(a[i], L"--scene") && i + 1 < n) { int k = 0; wchar_t *s = a[++i], *v; for (; s && k < MAX_ECRANS; s = v, k++) { if ((v = wcschr(s, L','))) *v++ = 0; if (nom_valide(s)) wcscpy(choix[k], s); } }
    }
    LocalFree(a);
    if (garde) { HANDLE h = OpenProcess(SYNCHRONIZE, FALSE, (DWORD)garde); if (h) { SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1); WaitForSingleObject(h, INFINITE); CloseHandle(h); } Sleep(300); barre_windows(1); icones_bureau(1); return 0; }
    if (arret) { HWND f = NULL; while ((f = FindWindowExW(NULL, f, L"CYBEROS Fond base", NULL))) PostMessageW(f, WM_FERMER, 0, 0); return 0; }
    /* l'essai en fenêtre ne prend pas le verrou : il n'empêche pas le vrai fond de démarrer */
    if (!mode_fenetre) { verrou = CreateMutexW(NULL, TRUE, L"Local\\CYBEROS_Fond"); if (GetLastError() == ERROR_ALREADY_EXISTS) { CloseHandle(verrou); return 0; } }
    journal(L"Démarrage"); CoInitializeEx(NULL, COINIT_APARTMENTTHREADED); CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, &IID_IWICImagingFactory, (void **)&wic); lister_scenes(); lister_mes_fonds();
    if (!wic || !nb_scenes) { journal(L"Aucun fond trouvé dans les dossiers scenes et mes-fonds"); return 2; }
    memset(&c, 0, sizeof c); c.lpfnWndProc = fenetre; c.hInstance = in; c.lpszClassName = NOM; c.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW); RegisterClassW(&c); c.lpszClassName = L"CYBEROS Fond base"; RegisterClassW(&c);
    msg_barre = RegisterWindowMessageW(L"TaskbarCreated"); fen_base = CreateWindowExW(WS_EX_TOOLWINDOW, L"CYBEROS Fond base", NOM, WS_POPUP, 0, 0, 0, 0, NULL, NULL, in, NULL);
    if (mode_fenetre) {
        int x = 0, y = 0, k = 1, lx = GetSystemMetrics(SM_CXSCREEN), hy = GetSystemMetrics(SM_CYSCREEN);      /* l'écran principal est le premier, comme dans le menu */
        EnumDisplayMonitors(NULL, NULL, ajouter_ecran, 0);
        for (i = 0; i < nb_ecrans; i++) if (ecrans[i].principal ? ecran_essai == 1 : ecran_essai == ++k) { x = ecrans[i].r.left; y = ecrans[i].r.top; lx = ecrans[i].r.right - x; hy = ecrans[i].r.bottom - y; }
        fen_essai = CreateWindowExW(0, NOM, L"CYBEROS Fond (essai)", (agrandie == 2 ? WS_POPUP : WS_OVERLAPPEDWINDOW) | (sortie_image[0] ? 0 : WS_VISIBLE) | WS_CLIPCHILDREN, agrandie == 2 ? x : x + 40, agrandie == 2 ? y : y + 40, agrandie == 2 ? lx : 1296, agrandie == 2 ? hy : 759, NULL, NULL, in, NULL); if (agrandie == 1) ShowWindow(fen_essai, SW_SHOWMAXIMIZED);
    }
    SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS);
    if (!ouvrir_carte() || !placer()) { journal(L"Impossible de démarrer, je me ferme"); retirer(); fermer_carte(); return 3; }
    ouvrir_interface();
    if (!mode_fenetre && !essai) {
        pn = RegisterPowerSettingNotification(fen_base, &GUID_CONSOLE_DISPLAY_STATE, DEVICE_NOTIFY_WINDOW_HANDLE);
        icone.cbSize = sizeof icone; icone.hWnd = fen_base; icone.uID = 1; icone.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP; icone.uCallbackMessage = WM_ICONE; icone.hIcon = LoadIconW(in, MAKEINTRESOURCEW(1)); if (!icone.hIcon) icone.hIcon = LoadIconW(NULL, (LPCWSTR)IDI_APPLICATION); wcscpy(icone.szTip, NOM); Shell_NotifyIconW(NIM_ADD, &icone);
    }
    minuteur = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS); if (!minuteur) minuteur = CreateWaitableTimerExW(NULL, NULL, 0, TIMER_ALL_ACCESS);
    der = suivante = debut = horloge(); temps = 3; chauffe = essai != 0; peindre = 1;
    for (;;) {
        double t, pas; LARGE_INTEGER q;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) goto fin; TranslateMessage(&m); DispatchMessageW(&m); }
        if (!mode_fenetre && !essai && fen_hote && !IsWindow(fen_hote)) refaire = 2;       /* l'explorateur a redémarré */
        if (app && ID3D11Device_GetDeviceRemovedReason(app) != S_OK) { journal(L"Carte graphique perdue, je recommence"); retirer(); fermer_carte(); refaire = 1; }
        if (refaire) {
            int r = refaire; refaire = 0; retirer(); if (r == 3) fermer_carte(); Sleep(r == 2 ? 1500 : 400);
            if ((!app && !ouvrir_carte()) || !placer()) {      /* bureau ou pilote pas encore revenu : on réessaie */
                retirer(); if (essai) { code = 3; break; }
                muet = 1; Sleep(2000); refaire = 2; continue;
            }
            if (muet) { muet = 0; journal(L"De nouveau en place"); }
            ouvrir_interface();
            verif = 0; peindre = 1; verifier_ajout();
        }
        t = horloge();
        if (t - verif > (dort ? .6 : 1.0)) { const wchar_t *r = raison_pause(); verif = t; if ((r && !dort) || (!r && dort)) journal(r ? L"Pause : %ls" : L"Reprise", r); dort = r; if (!r) trim = 0; }
        /* un message réveille l'attente avant l'heure : on ne dessine pas pour autant, sinon la cadence s'emballe */
        apres = interface_tour(t, dort != NULL);                                 /* les barres ont leur propre rythme : la souris, l'heure, les fenêtres qui s'ouvrent */
        if (!peindre && !a_voir && t < suivante - .001) {
            q.QuadPart = -(LONGLONG)(max(.0005, min(suivante, apres) - t) * 1e7);
            SetWaitableTimer(minuteur, &q, 0, NULL, NULL, FALSE); MsgWaitForMultipleObjects(1, &minuteur, FALSE, 2000, QS_ALLINPUT); continue;
        }
        if (dort) vitesse = 0; else vitesse += (1 - vitesse) * min(1, (t - der) * 3.5);
        temps = fmod(temps + min(.2, t - der) * vitesse, 3600); der = t;
        if (!dort || peindre || a_voir) {                                 /* en pause : une seule image après un changement, pour ne pas rester noir */
            int k = essai ? tour % 4 : -1, vus = 0; if (k >= 0) chrono_lire(k); if (k >= 0 && !chronos[k].occupe) chrono_debut(k); else k = -1;
            for (i = 0; i < nb_scenes; i++) if (scenes[i].film) scenes[i].film->neuf = -1;
            for (i = 0; i < nb_ecrans; i++) {                   /* chaque écran a sa cadence : celle de sa vidéo, ou celle des fonds dessinés */
                Ecran *e = &ecrans[i]; Film *f = e->scene ? e->scene->film : NULL; pas = periode(e); e->montrer = 0;
                if (!peindre && !(a_voir >> i & 1)) {
                    if (e->cache || t < e->du - .002) continue;
                    if (e->scene && e->scene->genre == 3) { e->du = t + 60; continue; }      /* image fixe : rien à refaire */
                }
                if (t >= e->du - .002) { e->du += pas; if (e->du < t || e->du > t + 2 * pas) e->du = t + pas; }
                if (f) { if (f->neuf < 0) { f->neuf = avancer(e->scene, f->der > 0 && !dort ? min(.2, t - f->der) * vitesse : 0); f->der = t; } if (!f->neuf && !peindre && !(a_voir >> i & 1)) continue; }
                dessiner(e); e->montrer = 1;
                peindre_interface(e, t, peindre);
            }
            if (k >= 0) chrono_fin(k);
            if (sortie_image[0] && horloge() - debut > 5 && nb_ecrans && ecrans[0].montrer) { code = enregistrer_image(&ecrans[0]) ? 0 : 4; break; }
            for (i = 0; i < nb_ecrans; i++) if (ecrans[i].montrer) { IDXGISwapChain1_Present(ecrans[i].chaine, vus ? 0 : 1, 0); vus++; }
            peindre = a_voir = 0; images += !!vus; tour++;
            suivante = t + 1; for (i = 0; i < nb_ecrans; i++) if (!ecrans[i].cache && ecrans[i].du < suivante) suivante = ecrans[i].du;
            if (chauffe && horloge() - debut >= 1) { chauffe = 0; debut = horloge(); cpu0 = cpu_s(); images = 0; gpu_ms = 0; gpu_n = 0; }   /* la première seconde ne compte pas */
            else if (essai && !chauffe && horloge() - debut >= essai) { ecrire_mesures(horloge() - debut, images, cpu_s() - cpu0); break; }
        } else {
            suivante = t + .6;
            if (++trim == 15) {                                 /* 9 secondes de pause : la mémoire est rendue au jeu */
                IDXGIDevice3 *x = NULL; for (i = 0; i < nb_scenes; i++) if (scenes[i].film) fermer_lecteur(scenes[i].film);
                if (SUCCEEDED(ID3D11Device_QueryInterface(app, &IID_IDXGIDevice3, (void **)&x))) { ID3D11DeviceContext_ClearState(ctx); IDXGIDevice3_Trim(x); LIBERER(x); }
            }
        }
    }
fin:
    muet = 0; journal(L"Fermeture"); if (icone.cbSize) Shell_NotifyIconW(NIM_DELETE, &icone); if (pn) UnregisterPowerSettingNotification(pn);
    retirer(); fermer_carte(); LIBERER(wic); CoUninitialize(); if (minuteur) CloseHandle(minuteur); if (verrou) CloseHandle(verrou); return code;
}
