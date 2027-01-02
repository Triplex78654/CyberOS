/* La musique : ce que Windows sait déjà du morceau en cours (Spotify, navigateur, lecteur de musique...), lu dans son interface officielle.
   Un fil à part regarde toutes les deux secondes, seulement si un gadget de musique est affiché. Rien n'est enregistré.
   Les paroles viennent de LRCLIB, un service libre, gratuit et sans compte (https://lrclib.net) : on lui envoie le titre, l'artiste et la durée.
   Cette demande est coupée au départ : « paroles = 1 » dans reglages.txt, ou le menu, l'active. Les fonctions de Windows sont appelées par leur numéro dans la table (fichier officiel Windows.Media.Control). */
#include <winhttp.h>
#define WM_MUSIQUE (WM_APP + 5)
typedef struct { double t; const wchar_t *s; } Vers;
typedef struct { wchar_t titre[160], artiste[160], album[160]; int la, joue, pl, ph, nb; double pos, duree; ULONGLONG vu; unsigned char *pixels; wchar_t *texte; Vers *vers; } Morceau;
static CRITICAL_SECTION cle_musique; static HANDLE fil_musique, stop_musique; static Morceau recu; static int recu_neuf, paroles;

#define INV(o, n, T) ((HRESULT (STDMETHODCALLTYPE *) T)(*(void ***)(o))[n])
#define LACHER(o) do { if (o) { ((ULONG (STDMETHODCALLTYPE *)(void *))(*(void ***)(o))[2])(o); (o) = NULL; } } while (0)
typedef struct Chaine_ *Chaine;                    /* HSTRING, le texte de WinRT */
static struct { HRESULT (WINAPI *init)(int); HRESULT (WINAPI *usine)(Chaine, REFIID, void **); HRESULT (WINAPI *creer)(const wchar_t *, UINT32, Chaine *); HRESULT (WINAPI *jeter)(Chaine); const wchar_t *(WINAPI *lire)(Chaine, UINT32 *); HRESULT (WINAPI *flux)(IUnknown *, REFIID, void **); } rt;

static void *attendre(void *op) {                  /* attend la réponse d'une demande de WinRT, deux secondes au plus */
    static const IID INFO = { 0x36, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } }; void *i = NULL, *r = NULL; int e = 0, n; if (!op) return NULL;
    if (SUCCEEDED(INV(op, 0, (void *, REFIID, void **))(op, &INFO, &i))) { for (n = 0; n < 200 && SUCCEEDED(INV(i, 7, (void *, int *))(i, &e)) && !e; n++) Sleep(10); LACHER(i); if (e == 1 && FAILED(INV(op, 8, (void *, void **))(op, &r))) r = NULL; }
    LACHER(op); return r;
}
static void texte_rt(void *o, int n, wchar_t *d, size_t t) { Chaine s = NULL; const wchar_t *c; d[0] = 0; if (SUCCEEDED(INV(o, n, (void *, Chaine *))(o, &s)) && s) { if ((c = rt.lire(s, NULL))) copier(d, c, t); rt.jeter(s); } }

/* ---------- les paroles ---------- */
static char *demander(const wchar_t *chemin_web) {  /* https://lrclib.net, réponse en texte, 200 Ko au plus */
    static HMODULE m; typedef HINTERNET (WINAPI *O)(LPCWSTR, DWORD, LPCWSTR, LPCWSTR, DWORD); typedef HINTERNET (WINAPI *C)(HINTERNET, LPCWSTR, INTERNET_PORT, DWORD); typedef HINTERNET (WINAPI *Q)(HINTERNET, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR *, DWORD);
    typedef BOOL (WINAPI *S)(HINTERNET, LPCWSTR, DWORD, LPVOID, DWORD, DWORD, DWORD_PTR); typedef BOOL (WINAPI *R)(HINTERNET, LPVOID); typedef BOOL (WINAPI *L)(HINTERNET, LPVOID, DWORD, LPDWORD); typedef BOOL (WINAPI *F)(HINTERNET); typedef BOOL (WINAPI *T)(HINTERNET, int, int, int, int); typedef BOOL (WINAPI *H)(HINTERNET, DWORD, LPCWSTR, LPVOID, LPDWORD, LPDWORD);
    O o; C c; Q q; S s; R r; L l; F f; T t; H e; HINTERNET a = NULL, b = NULL, d = NULL; char *p = NULL; DWORD n = 0, lu, code = 0, tc = sizeof code; if (!m && !(m = LoadLibraryExW(L"winhttp.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32))) return NULL;
#define P(v, N) v = (void *)GetProcAddress(m, N)
    P(o, "WinHttpOpen"); P(c, "WinHttpConnect"); P(q, "WinHttpOpenRequest"); P(s, "WinHttpSendRequest"); P(r, "WinHttpReceiveResponse"); P(l, "WinHttpReadData"); P(f, "WinHttpCloseHandle"); P(t, "WinHttpSetTimeouts"); P(e, "WinHttpQueryHeaders");
#undef P
    if (!o || !c || !q || !s || !r || !l || !f || !t || !e) return NULL;
    if ((a = o(L"CYBEROS/1.0 (https://github.com/Triplex78654/CyberOS)", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, NULL, NULL, 0)) && t(a, 4000, 4000, 4000, 6000) && (b = c(a, L"lrclib.net", INTERNET_DEFAULT_HTTPS_PORT, 0)) && (d = q(b, L"GET", chemin_web, NULL, NULL, NULL, WINHTTP_FLAG_SECURE)) && s(d, NULL, 0, NULL, 0, 0, 0) && r(d, NULL) &&
        e(d, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, NULL, &code, &tc, NULL) && code == 200 && (p = HeapAlloc(GetProcessHeap(), 0, 200001))) { while (n < 200000 && l(d, p + n, 200000 - n, &lu) && lu) n += lu; p[n] = 0; }
    if (d) f(d);
    if (b) f(b);
    if (a) f(a);
    return p;
}
static size_t coder(const wchar_t *s, wchar_t *d, size_t n) { char u[700]; size_t k = 0, i; u[0] = 0; WideCharToMultiByte(CP_UTF8, 0, s, -1, u, 699, NULL, NULL); for (i = 0; u[i] && k + 4 < n; i++) { unsigned char c = (unsigned char)u[i]; if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-' || c == '_' || c == '.') d[k++] = c; else { _snwprintf(d + k, 4, L"%%%02X", c); k += 3; } } d[k] = 0; return k; }
static void chercher_paroles(Morceau *m) {          /* des lignes « [mm:ss.cc] texte » dans une réponse JSON */
    wchar_t w[2400]; size_t k; char *j, *p, *d; wchar_t *t, *l, *s; int n = 0; if (!paroles || !m->titre[0] || !m->artiste[0]) return;
    k = (size_t)_snwprintf(w, 60, L"/api/get?artist_name="); k += coder(m->artiste, w + k, 800); k += (size_t)_snwprintf(w + k, 20, L"&track_name="); k += coder(m->titre, w + k, 800); if (m->duree > 1) _snwprintf(w + k, 30, L"&duration=%d", (int)(m->duree + .5)); w[2399] = 0;
    if (!(j = demander(w))) return;
    if ((p = strstr(j, "\"syncedLyrics\":\""))) {
        for (p += 16, d = p; *p && *p != '"'; ) { if (*p == '\\' && p[1]) { p++; if (*p == 'n') { *d++ = '\n'; p++; } else if (*p == 'u') { unsigned c = 0; sscanf(p + 1, "%4x", &c); p += strlen(p) > 5 ? 5 : strlen(p); if (c < 128) *d++ = (char)c; else if (c < 2048) { *d++ = (char)(192 | c >> 6); *d++ = (char)(128 | (c & 63)); } else { *d++ = (char)(224 | c >> 12); *d++ = (char)(128 | (c >> 6 & 63)); *d++ = (char)(128 | (c & 63)); } } else if (*p == 'r' || *p == 't') p++; else *d++ = *p++; } else *d++ = *p++; }
        *d = 0; p = strstr(j, "\"syncedLyrics\":\"") + 16; k = strlen(p) + 1;
        if ((t = HeapAlloc(GetProcessHeap(), 0, k * sizeof *t)) && (m->vers = HeapAlloc(GetProcessHeap(), 0, 500 * sizeof *m->vers))) { MultiByteToWideChar(CP_UTF8, 0, p, -1, t, (int)k); for (l = t; l && *l && n < 500; l = s) { int a, b, c = 0; if ((s = wcschr(l, L'\n'))) *s++ = 0; if (swscanf(l, L"[%d:%d.%d]", &a, &b, &c) < 2) continue; if (!(l = wcschr(l, L']'))) continue; for (l++; *l == L' '; l++) ; m->vers[n].t = a * 60 + b + c / (c > 99 ? 1000. : 100.); m->vers[n++].s = l; } m->texte = t; m->nb = n; }
        else if (t) HeapFree(GetProcessHeap(), 0, t);
    }
    HeapFree(GetProcessHeap(), 0, j);
}

/* ---------- le morceau ---------- */
static void lire_pochette(IWICImagingFactory *w, void *ref, Morceau *m) {
    void *f = attendre(({ void *o = NULL; if (FAILED(INV(ref, 6, (void *, void **))(ref, &o))) o = NULL; o; })); IStream *s = NULL; IWICBitmapDecoder *d = NULL; IWICBitmapFrameDecode *i = NULL; IWICFormatConverter *c = NULL; IWICBitmapScaler *z = NULL; UINT l = 0, h = 0; double e; if (!f) return;
    if (rt.flux && SUCCEEDED(rt.flux(f, &IID_IStream, (void **)&s)) && SUCCEEDED(IWICImagingFactory_CreateDecoderFromStream(w, s, NULL, WICDecodeMetadataCacheOnDemand, &d)) && SUCCEEDED(IWICBitmapDecoder_GetFrame(d, 0, &i)) && SUCCEEDED(IWICBitmapFrameDecode_GetSize(i, &l, &h)) && l && h && SUCCEEDED(IWICImagingFactory_CreateBitmapScaler(w, &z))) {
        e = min(1, 240. / min(l, h)); m->pl = max(1, (int)(l * e)); m->ph = max(1, (int)(h * e));
        if (m->pl <= 2000 && m->ph <= 2000 && SUCCEEDED(IWICBitmapScaler_Initialize(z, (IWICBitmapSource *)i, m->pl, m->ph, WICBitmapInterpolationModeFant)) && SUCCEEDED(IWICImagingFactory_CreateFormatConverter(w, &c)) && SUCCEEDED(IWICFormatConverter_Initialize(c, (IWICBitmapSource *)z, &GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, NULL, 0, WICBitmapPaletteTypeCustom)) &&
            (m->pixels = HeapAlloc(GetProcessHeap(), 0, (size_t)m->pl * m->ph * 4)) && FAILED(IWICFormatConverter_CopyPixels(c, NULL, m->pl * 4, m->pl * m->ph * 4, m->pixels))) { HeapFree(GetProcessHeap(), 0, m->pixels); m->pixels = NULL; }
    }
    LIBERER(c); LIBERER(z); LIBERER(i); LIBERER(d); LIBERER(s); LACHER(f);
}
static void vider_morceau(Morceau *m) { if (m->pixels) HeapFree(GetProcessHeap(), 0, m->pixels); if (m->texte) HeapFree(GetProcessHeap(), 0, m->texte); if (m->vers) HeapFree(GetProcessHeap(), 0, m->vers); memset(m, 0, sizeof *m); }
static void envoyer(Morceau *m) { EnterCriticalSection(&cle_musique); vider_morceau(&recu); recu = *m; recu_neuf = 1; LeaveCriticalSection(&cle_musique); m->pixels = NULL; m->texte = NULL; m->vers = NULL; PostMessageW(fen_base, WM_MUSIQUE, 0, 0); }
static DWORD WINAPI ecouter(void *x) {
    static const wchar_t NOMS[] = L"Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager"; static const IID ST = { 0x2050c4ee, 0x11a0, 0x57de, { 0xae, 0xd7, 0xc9, 0x7c, 0x70, 0x33, 0x82, 0x45 } };
    HMODULE c = LoadLibraryExW(L"combase.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32), s = LoadLibraryExW(L"shcore.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32); Chaine n = NULL; void *st = NULL, *g = NULL, *o = NULL; IWICImagingFactory *w = NULL; Morceau m, a; int neuf; (void)x;
    memset(&m, 0, sizeof m); memset(&a, 0, sizeof a); a.la = -1; if (!c) return 0;
    rt.init = (void *)GetProcAddress(c, "RoInitialize"); rt.usine = (void *)GetProcAddress(c, "RoGetActivationFactory"); rt.creer = (void *)GetProcAddress(c, "WindowsCreateString"); rt.jeter = (void *)GetProcAddress(c, "WindowsDeleteString"); rt.lire = (void *)GetProcAddress(c, "WindowsGetStringRawBuffer"); if (s) rt.flux = (void *)GetProcAddress(s, "CreateStreamOverRandomAccessStream");
    if (!rt.init || !rt.usine || !rt.creer || !rt.jeter || !rt.lire || FAILED(rt.init(1))) return 0;
    CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, &IID_IWICImagingFactory, (void **)&w);
    if (SUCCEEDED(rt.creer(NOMS, (UINT32)wcslen(NOMS), &n)) && SUCCEEDED(rt.usine(n, &ST, &st)) && SUCCEEDED(INV(st, 6, (void *, void **))(st, &o))) g = attendre(o);
    if (n) rt.jeter(n);
    LACHER(st); if (!g) journal(L"Musique : Windows ne donne pas le morceau en cours");
    while (g) {
        void *se = NULL, *i = NULL, *l = NULL, *p = NULL, *r = NULL; int e = 0; LONGLONG t0 = 0, t1 = 0, po = 0, maj = 0; FILETIME ft; memset(&m, 0, sizeof m);
        if (SUCCEEDED(INV(g, 6, (void *, void **))(g, &se)) && se) {
            if (SUCCEEDED(INV(se, 9, (void *, void **))(se, &i)) && i) { INV(i, 7, (void *, int *))(i, &e); m.joue = e == 4; LACHER(i); }
            if (SUCCEEDED(INV(se, 8, (void *, void **))(se, &l)) && l) { INV(l, 6, (void *, LONGLONG *))(l, &t0); INV(l, 7, (void *, LONGLONG *))(l, &t1); INV(l, 10, (void *, LONGLONG *))(l, &po); INV(l, 11, (void *, LONGLONG *))(l, &maj); LACHER(l); }
            if (e > 1 && SUCCEEDED(INV(se, 7, (void *, void **))(se, &o)) && (p = attendre(o))) { texte_rt(p, 6, m.titre, 160); texte_rt(p, 9, m.artiste, 160); texte_rt(p, 10, m.album, 160); m.la = m.titre[0] != 0; }
        }
        m.duree = (t1 - t0) / 1e7; GetSystemTimeAsFileTime(&ft); m.pos = (po - t0) / 1e7; if (m.joue && maj > 0) { double d = (((LONGLONG)ft.dwHighDateTime << 32 | ft.dwLowDateTime) - maj) / 1e7; if (d > 0 && d < 7200) m.pos += d; } m.vu = GetTickCount64();
        neuf = m.la != a.la || wcscmp(m.titre, a.titre) || wcscmp(m.artiste, a.artiste);
        if (neuf || m.joue != a.joue || fabs(m.duree - a.duree) > 1 || fabs(m.pos - a.pos - (a.joue ? (m.vu - a.vu) / 1000. : 0)) > 1.5) {
            if (neuf && m.la) { if (w && SUCCEEDED(INV(p, 15, (void *, void **))(p, &r)) && r) { lire_pochette(w, r, &m); LACHER(r); } a = m; a.pixels = NULL; envoyer(&m); m = a; chercher_paroles(&m); if (m.nb) { Morceau k = m; k.pl = -1; envoyer(&k); } }      /* d'abord le titre, puis les paroles quand elles arrivent */
            else { a = m; m.pl = -1; m.nb = -1; envoyer(&m); }
        }
        LACHER(p); LACHER(se); if (WaitForSingleObject(stop_musique, 2000) != WAIT_TIMEOUT) break;
    }
    LACHER(g); LIBERER(w); return 0;
}
static void ouvrir_musique(void) { static int pret; if (fil_musique || exemple) return; if (!pret) { pret = 1; InitializeCriticalSection(&cle_musique); stop_musique = CreateEventW(NULL, TRUE, FALSE, NULL); } ResetEvent(stop_musique); fil_musique = CreateThread(NULL, 0, ecouter, NULL, 0, NULL); }
static void fermer_musique(void) { if (!fil_musique) return; SetEvent(stop_musique); WaitForSingleObject(fil_musique, 6000); CloseHandle(fil_musique); fil_musique = NULL; }
