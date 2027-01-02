/* La barre de CYBEROS : en bas de chaque écran, une plaque de verre avec les applis, les réglages, la recherche et l'heure.
   Elle fait partie du moteur : le verre courbe directement le fond animé, sans jamais copier l'écran.
   Tout passe par les fonctions publiques de Windows : aucun crochet, aucune injection, aucun fichier de Windows modifié.
   La barre de Windows est seulement cachée pendant ce temps. Elle revient quand on quitte, et même si ce programme plante (voir « garde »).

   barre.txt, à côté du programme : une appli par ligne, « nom | cible ». La cible est un programme, un raccourci, un dossier,
   un fichier, une adresse, « navigateur » (celui choisi dans Windows), « bureau », « ms-settings: » ou « shell:AppsFolder\... » pour le Store.
   Glisser une appli ou un dossier sur la barre l'ajoute aussi. */

enum { G_APPLI, G_TRAIT, G_DEMARRER, G_RECHERCHE, G_HEURE };
#define MAX_TUILES 60
#define WM_APPBARRE (WM_APP + 4)
#define REGLAGES L"windows.immersivecontrolpanel_cw5n1h2txyewy!microsoft.windows.immersivecontrolpanel"
#define MAGASIN L"Microsoft.WindowsStore_8wekyb3d8bbwe!App"
#define EXPLORATEUR L"Microsoft.Windows.Explorer"

typedef struct {
    int genre, epingle, nb;                       /* nb : fenêtres ouvertes */
    ID2D1Bitmap1 *icone[MAX_ECRANS];              /* déjà à la bonne taille pour chaque barre */
    wchar_t nom[80], cible[MAX_PATH], exe[MAX_PATH], aumid[140];
    HWND fen[12];
} Tuile;

typedef struct {
    HWND fen, vue;                                /* fen reçoit la souris, juste sur la plaque ; vue montre la barre et laisse passer la souris */
    HMONITOR moniteur;
    RECT m, r, place;                             /* l'écran, la plaque de verre, et la place demandée à Windows */
    int cachee, inscrite, survol, appui, sale, lumiere;
    float l, k, icone, zoom[MAX_TUILES], x[MAX_TUILES], w[MAX_TUILES], nom;      /* en unités ; nom : opacité de l'étiquette */
    double t, depuis;
    IDXGISwapChain1 *chaine; ID3D11RenderTargetView *cible; IUnknown *compo, *visuel; Feuille feuille;
} Barre;

static Tuile tuiles[MAX_TUILES]; static int nb_tuiles;
static Barre barres[MAX_ECRANS]; static int nb_barres, barre, barre_essai, inventaire_du, minute = -1;
static double windows_visible, relire;                    /* heure où la barre de Windows a été montrée à la demande, 0 sinon */
#define HAUT 64.f                                 /* hauteur de la plaque */
#define DESSOUS 10.f
#define COTE 40.f                                 /* de la place autour, pour l'ombre, et au-dessus pour l'étiquette et le chat */
#define AU_DESSUS 64.f
static int exemple;                                /* --exemple : des données inventées, pour les images de présentation */
static int reseau = 1;                             /* 1 : sans fil, 2 : par câble */
static IUnknown *dcomp; static UINT msg_coque; static FILETIME date_liste;

/* ---------- retrouver une appli : son programme, son identifiant, son nom ---------- */
static int finit(const wchar_t *s, const wchar_t *f) { size_t a = wcslen(s), b = wcslen(f); return a >= b && !_wcsicmp(s + a - b, f); }
static int commence(const wchar_t *s, const wchar_t *d) { return !_wcsnicmp(s, d, wcslen(d)); }
static const wchar_t *fichier_de(const wchar_t *c) { const wchar_t *p = wcsrchr(c, L'\\'); return p ? p + 1 : c; }
static void copier(wchar_t *d, const wchar_t *s, size_t n) { wcsncpy(d, s, n - 1); d[n - 1] = 0; }
static void lire_propriete(IPropertyStore *p, wchar_t *d, size_t n) { PROPVARIANT v; PropVariantInit(&v); if (SUCCEEDED(IPropertyStore_GetValue(p, &PKEY_AppUserModel_ID, &v)) && v.vt == VT_LPWSTR && v.pwszVal) copier(d, v.pwszVal, n); PropVariantClear(&v); }
static void lire_raccourci(Tuile *t) {
    IShellLinkW *l = NULL; IPersistFile *f = NULL; IPropertyStore *p = NULL; wchar_t a[400] = L"", *q, *z;
    if (FAILED(CoCreateInstance(&CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, &IID_IShellLinkW, (void **)&l))) return;
    if (SUCCEEDED(IShellLinkW_QueryInterface(l, &IID_IPersistFile, (void **)&f)) && SUCCEEDED(IPersistFile_Load(f, t->cible, STGM_READ))) {
        IShellLinkW_GetPath(l, t->exe, MAX_PATH, NULL, 0); IShellLinkW_GetArguments(l, a, 399);
        if (SUCCEEDED(IShellLinkW_QueryInterface(l, &IID_IPropertyStore, (void **)&p))) lire_propriete(p, t->aumid, 140);
        /* Discord et d'autres passent par un programme de mise à jour : la vraie appli est nommée dans les options */
        if ((q = wcsstr(a, L"--processStart"))) { q += 14; while (*q == L' ' || *q == L'"') q++; for (z = q; *z && *z != L'"' && *z != L' '; z++) ; *z = 0; if (*q && (z = wcsrchr(t->exe, L'\\')) && z - t->exe + wcslen(q) < MAX_PATH - 2) wcscpy(z + 1, q); }
    }
    LIBERER(p); LIBERER(f); LIBERER(l);
    /* le raccourci de l'explorateur ne dit pas quel programme il ouvre */
    if (!t->exe[0] && (!_wcsicmp(t->aumid, EXPLORATEUR) || commence(fichier_de(t->cible), L"File Explorer") || commence(fichier_de(t->cible), L"Explorateur de fichiers"))) { wcscpy(t->aumid, EXPLORATEUR); GetWindowsDirectoryW(t->exe, MAX_PATH - 20); wcscat(t->exe, L"\\explorer.exe"); }
}
static void resoudre(Tuile *t) {
    DWORD n = MAX_PATH; const wchar_t *c = t->cible;
    t->exe[0] = t->aumid[0] = 0;
    if (!_wcsicmp(c, L"navigateur")) { if (FAILED(AssocQueryStringW(ASSOCF_NONE, ASSOCSTR_EXECUTABLE, L"https", L"open", t->exe, &n))) t->exe[0] = 0; }
    else if (commence(c, L"ms-settings:")) wcscpy(t->aumid, REGLAGES);
    else if (commence(c, L"shell:AppsFolder\\")) {   /* une appli du Store, ou un programme que Windows connaît par son identifiant : il dit alors où est le programme */
        static const PROPERTYKEY CIBLE_PK = { { 0xB9B4B3FC, 0x2B51, 0x4A42, { 0xB5, 0xD8, 0x32, 0x41, 0x46, 0xAF, 0xCF, 0x25 } }, 2 }; IShellItem2 *x = NULL; wchar_t *e = NULL;
        copier(t->aumid, c + 17, 140); if (SUCCEEDED(SHCreateItemFromParsingName(c, NULL, &IID_IShellItem2, (void **)&x))) { if (SUCCEEDED(IShellItem2_GetString(x, &CIBLE_PK, &e)) && e) { if (finit(e, L".exe")) copier(t->exe, e, MAX_PATH); CoTaskMemFree(e); } LIBERER(x); }
    }
    else if (finit(c, L".lnk")) lire_raccourci(t);
    else if (!_wcsicmp(c, L"explorer.exe")) { wcscpy(t->aumid, EXPLORATEUR); GetWindowsDirectoryW(t->exe, MAX_PATH - 20); wcscat(t->exe, L"\\explorer.exe"); }
    else if (finit(c, L".exe")) copier(t->exe, c, MAX_PATH);
    if (!t->nom[0] && t->exe[0]) { n = 79; if (FAILED(AssocQueryStringW(ASSOCF_INIT_BYEXENAME, ASSOCSTR_FRIENDLYAPPNAME, t->exe, NULL, t->nom, &n))) t->nom[0] = 0; }
    if (!t->nom[0] && !_wcsicmp(c, L"navigateur")) wcscpy(t->nom, L"Navigateur");
    if (!t->nom[0]) { wchar_t *p; copier(t->nom, fichier_de(c), 80); if ((p = wcsrchr(t->nom, L'.'))) *p = 0; }
}
/* 0 : pas la même appli ; sinon, plus le nombre est grand, plus c'est sûr */
static int ressemble(const Tuile *t, const wchar_t *exe, const wchar_t *aumid) {
    const wchar_t *a = fichier_de(t->exe), *b = fichier_de(exe);
    if (t->genre != G_APPLI) return 0;
    if (t->aumid[0] && aumid[0] && !_wcsicmp(t->aumid, aumid)) return 3;
    if (!t->exe[0] || !exe[0] || !_wcsicmp(b, L"ApplicationFrameHost.exe")) return 0;
    if (!_wcsicmp(t->exe, exe)) return 2;
    return a > t->exe && !_wcsnicmp(t->exe, exe, (size_t)(a - t->exe)) && !_wcsnicmp(a, b, 4) ? 1 : 0;      /* même dossier, et même début de nom : Steam et sa fenêtre */
}

/* ---------- la liste des applis épinglées ---------- */
static void chemin_liste(wchar_t *ch) { chemin(ch, L"%ls\\barre.txt", dossier); }
static void dater_liste(void) { wchar_t ch[MAX_PATH]; WIN32_FILE_ATTRIBUTE_DATA d; chemin_liste(ch); if (GetFileAttributesExW(ch, GetFileExInfoStandard, &d)) date_liste = d.ftLastWriteTime; }
static void ecrire_liste(void) {
    wchar_t ch[MAX_PATH]; char *t; int i, n = 0; HANDLE h; DWORD e; if (barre_essai) return;
    if (!(t = HeapAlloc(GetProcessHeap(), 0, 400 + MAX_TUILES * 1300))) return;
    n += sprintf(t + n, "# Applis de la barre, de gauche à droite : nom | cible\r\n# La cible est un programme, un raccourci, un dossier, une adresse, « navigateur » ou « ms-settings: ». Enregistre : la barre se met à jour seule.\r\n");
    for (i = 0; i < nb_tuiles; i++) if (tuiles[i].epingle) { char a[240], b[1000]; a[0] = b[0] = 0; WideCharToMultiByte(CP_UTF8, 0, tuiles[i].nom, -1, a, 239, NULL, NULL); WideCharToMultiByte(CP_UTF8, 0, tuiles[i].cible, -1, b, 999, NULL, NULL); n += sprintf(t + n, "%s | %s\r\n", a, b); }
    chemin_liste(ch); h = CreateFileW(ch, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL); if (h != INVALID_HANDLE_VALUE) { WriteFile(h, t, n, &e, NULL); CloseHandle(h); }
    HeapFree(GetProcessHeap(), 0, t); dater_liste();
}
static void oublier_icone(Tuile *t) { int i; for (i = 0; i < MAX_ECRANS; i++) LIBERER(t->icone[i]); }
static int place_epingles(void) { int i; for (i = nb_tuiles - 1; i >= 0; i--) if (tuiles[i].epingle) return i + 1; for (i = 0; i < nb_tuiles; i++) if (tuiles[i].genre == G_TRAIT) return i + 1; return nb_tuiles; }
static Tuile *inserer(int ou, int genre, const wchar_t *nom, const wchar_t *cible) {
    Tuile *t; if (nb_tuiles >= MAX_TUILES) return NULL;
    memmove(&tuiles[ou + 1], &tuiles[ou], (size_t)(nb_tuiles - ou) * sizeof *tuiles); nb_tuiles++; t = &tuiles[ou]; memset(t, 0, sizeof *t); t->genre = genre; copier(t->nom, nom ? nom : L"", 80); copier(t->cible, cible ? cible : L"", MAX_PATH); return t;
}
static void retirer_tuile(int i) { oublier_icone(&tuiles[i]); memmove(&tuiles[i], &tuiles[i + 1], (size_t)(nb_tuiles - i - 1) * sizeof *tuiles); nb_tuiles--; }
static int epingler(const wchar_t *nom, const wchar_t *cible) {      /* 0 si elle y est déjà */
    Tuile e, *t; int i, d = 0; memset(&e, 0, sizeof e); copier(e.nom, nom ? nom : L"", 80); copier(e.cible, cible, MAX_PATH); resoudre(&e);
    for (i = 0; i < nb_tuiles; i++) if (tuiles[i].genre == G_APPLI && (!_wcsicmp(tuiles[i].cible, cible) || ressemble(&tuiles[i], e.exe, e.aumid) > 1)) { if (tuiles[i].epingle) return 0; d = i; break; }
    if (d) { Tuile g = tuiles[d]; int ou; g.epingle = 1; memmove(&tuiles[d], &tuiles[d + 1], (size_t)(nb_tuiles - d - 1) * sizeof *tuiles); nb_tuiles--; ou = place_epingles(); memmove(&tuiles[ou + 1], &tuiles[ou], (size_t)(nb_tuiles - ou) * sizeof *tuiles); nb_tuiles++; tuiles[ou] = g; return 1; }
    if (!(t = inserer(place_epingles(), G_APPLI, e.nom, cible))) return 0;
    wcscpy(t->exe, e.exe); wcscpy(t->aumid, e.aumid); t->epingle = 1; return 1;
}
static int existe_au_magasin(const wchar_t *aumid) { wchar_t ch[200]; IShellItem *x = NULL; int ok; _snwprintf(ch, 199, L"shell:AppsFolder\\%ls", aumid); ch[199] = 0; ok = SUCCEEDED(SHCreateItemFromParsingName(ch, NULL, &IID_IShellItem, (void **)&x)); LIBERER(x); return ok; }
/* les applis épinglées dans la barre de Windows, dans leur ordre. Windows les garde dans le registre comme une suite de raccourcis : on les lit, on n'y écrit jamais */
static int lire_epingles(void) {
    static const BYTE S[20] = { 0x4C, 0, 0, 0, 1, 0x14, 2, 0, 0, 0, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x46 }; static const wchar_t APPLIS[] = L"::{4234d49b-0245-4df3-b780-3893943456e1}\\"; HKEY k; DWORD n = 0, i; BYTE *d = NULL; int nb = 0;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Taskband", 0, KEY_READ, &k)) return 0;
    if (!RegQueryValueExW(k, L"FavoritesResolve", NULL, NULL, NULL, &n) && n > 80 && n < 4u << 20 && (d = HeapAlloc(GetProcessHeap(), 0, n)) && !RegQueryValueExW(k, L"FavoritesResolve", NULL, NULL, d, &n))
        for (i = 0; i + 76 < n; i++) {
            IStream *s = NULL; IShellLinkW *l = NULL; IPersistStream *p = NULL; PIDLIST_ABSOLUTE id = NULL; IShellItem *x = NULL; wchar_t *nom = NULL, *ch = NULL, c[MAX_PATH]; if (memcmp(d + i, S, 20)) continue;
            if ((s = SHCreateMemStream(d + i, n - i)) && SUCCEEDED(CoCreateInstance(&CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, &IID_IShellLinkW, (void **)&l)) && SUCCEEDED(IShellLinkW_QueryInterface(l, &IID_IPersistStream, (void **)&p)) && SUCCEEDED(IPersistStream_Load(p, s)) &&
                SUCCEEDED(IShellLinkW_GetIDList(l, &id)) && id && SUCCEEDED(SHCreateItemFromIDList(id, &IID_IShellItem, (void **)&x)) && SUCCEEDED(IShellItem_GetDisplayName(x, SIGDN_DESKTOPABSOLUTEPARSING, &ch)) && ch) {
                if (FAILED(IShellItem_GetDisplayName(x, SIGDN_NORMALDISPLAY, &nom))) nom = NULL;
                if (commence(ch, APPLIS)) { _snwprintf(c, MAX_PATH - 1, L"shell:AppsFolder\\%ls", ch + wcslen(APPLIS)); c[MAX_PATH - 1] = 0; } else if (wcschr(ch, L'!') && !wcschr(ch, L'\\')) { _snwprintf(c, MAX_PATH - 1, L"shell:AppsFolder\\%ls", ch); c[MAX_PATH - 1] = 0; } else copier(c, ch, MAX_PATH);
                if (sortie_image[0]) journal(L"   épinglé dans Windows : %ls | %ls", nom ? nom : L"", c);
                if (nom && finit(nom, L".lnk")) nom[wcslen(nom) - 4] = 0;
                epingler(nom, c); nb++;
            }
            if (nom) CoTaskMemFree(nom);
            if (ch) CoTaskMemFree(ch);
            if (id) CoTaskMemFree(id);
            LIBERER(x); LIBERER(p); LIBERER(l); LIBERER(s); i += 75;
        }
    if (d) HeapFree(GetProcessHeap(), 0, d);
    RegCloseKey(k); return nb;
}
static void liste_de_depart(void) {                /* l'explorateur, le navigateur, les réglages, puis ce qui est déjà épinglé dans la barre de Windows */
    wchar_t ch[MAX_PATH]; WIN32_FIND_DATAW d; HANDLE h; int i;
    epingler(L"Bureau", L"bureau"); epingler(L"Explorateur", L"explorer.exe"); epingler(L"", L"navigateur"); epingler(L"Réglages", L"ms-settings:");
    if (!lire_epingles() && existe_au_magasin(MAGASIN)) epingler(L"Microsoft Store", L"shell:AppsFolder\\" MAGASIN);
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, ch)) && wcslen(ch) < 150) {
        wchar_t f[MAX_PATH]; wcscat(ch, L"\\Microsoft\\Internet Explorer\\Quick Launch\\User Pinned\\TaskBar"); chemin(f, L"%ls\\*.lnk", ch); h = FindFirstFileW(f, &d);
        if (h != INVALID_HANDLE_VALUE) { do { wchar_t n[MAX_PATH]; copier(n, d.cFileName, 80); if (wcsrchr(n, L'.')) *wcsrchr(n, L'.') = 0; chemin(f, L"%ls\\%ls", ch, d.cFileName); epingler(n, f); } while (FindNextFileW(h, &d)); FindClose(h); }
    }
    for (i = 0; i < nb_tuiles; i++) if (!_wcsicmp(tuiles[i].cible, L"navigateur") && !tuiles[i].exe[0]) { retirer_tuile(i); break; }
}
static void lire_liste(void) {
    wchar_t ch[MAX_PATH], w[700]; char *d, *l; int i;
    for (i = 0; i < nb_tuiles; i++) oublier_icone(&tuiles[i]);
    nb_tuiles = 0;
    inserer(nb_tuiles, G_DEMARRER, L"Démarrer", NULL); inserer(nb_tuiles, G_RECHERCHE, L"Rechercher", NULL); inserer(nb_tuiles, G_TRAIT, NULL, NULL);
    inserer(nb_tuiles, G_TRAIT, NULL, NULL); inserer(nb_tuiles, G_HEURE, L"", NULL);
    chemin_liste(ch);
    if ((d = lire(ch, NULL))) {
        l = (unsigned char)d[0] == 0xEF ? d + 3 : d;
        for (l = strtok(l, "\r\n"); l; l = strtok(NULL, "\r\n")) { wchar_t *p, *q; if (*l == '#') continue; w[0] = 0; MultiByteToWideChar(CP_UTF8, 0, l, -1, w, 699); w[699] = 0; if (!(p = wcschr(w, L'|'))) continue; for (q = p; q > w && q[-1] == L' '; q--) ; *q = 0; for (p++; *p == L' '; p++) ; for (q = p + wcslen(p); q > p && q[-1] == L' '; q--) ; *q = 0; if (*p && wcslen(p) < MAX_PATH) epingler(w, p); }
        HeapFree(GetProcessHeap(), 0, d); dater_liste();
    } else { liste_de_depart(); ecrire_liste(); }
}

/* ---------- les fenêtres ouvertes ---------- */
static void identifier(HWND f, wchar_t *exe, wchar_t *aumid) {
    DWORD p = 0, n = MAX_PATH; HANDLE h; IPropertyStore *s = NULL; exe[0] = aumid[0] = 0;
    if (SUCCEEDED(SHGetPropertyStoreForWindow(f, &IID_IPropertyStore, (void **)&s))) { lire_propriete(s, aumid, 140); LIBERER(s); }
    GetWindowThreadProcessId(f, &p); if (!(h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, p))) return;
    if (!QueryFullProcessImageNameW(h, 0, exe, &n)) exe[0] = 0;
    if (!aumid[0]) { typedef LONG (WINAPI *F)(HANDLE, UINT32 *, PWSTR); static F lu; static int cherche; UINT32 t = 140; if (!cherche) { cherche = 1; lu = (F)(void *)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetApplicationUserModelId"); } if (!lu || lu(h, &t, aumid)) aumid[0] = 0; }
    CloseHandle(h);
}
static int dans_la_barre(HWND f) {                 /* les mêmes règles qu'Alt + Tab */
    LONG_PTR ex = GetWindowLongPtrW(f, GWL_EXSTYLE); HWND o = GetWindow(f, GW_OWNER); int c = 0; wchar_t n[64] = L"";
    if (!IsWindowVisible(f) || GetWindowTextLengthW(f) <= 0) return 0;
    if (!(ex & WS_EX_APPWINDOW) && ((ex & (WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE)) || (o && IsWindowVisible(o)))) return 0;
    DwmGetWindowAttribute(f, DWMWA_CLOAKED, &c, sizeof c); if (c) return 0;
    GetClassNameW(f, n, 63); return wcscmp(n, L"Progman") && wcscmp(n, L"WorkerW") && wcscmp(n, L"Windows.UI.Core.CoreWindow") && !commence(n, L"Shell_") && !commence(n, L"CYBEROS");
}
static BOOL CALLBACK noter_fenetre(HWND f, LPARAM p) {
    wchar_t exe[MAX_PATH], aumid[140], c[MAX_PATH + 20]; int i, m = -1, s = 0, r; Tuile *t; (void)p;
    if (!dans_la_barre(f)) return TRUE;
    identifier(f, exe, aumid); if (!exe[0] && !aumid[0]) return TRUE;
    for (i = 0; i < nb_tuiles; i++) if ((r = ressemble(&tuiles[i], exe, aumid)) > s) { s = r; m = i; }
    if (m < 0) {                                   /* une appli ouverte qui n'est pas épinglée : elle vient après les autres */
        int ou = nb_tuiles; for (i = nb_tuiles - 1; i >= 0; i--) if (tuiles[i].genre == G_TRAIT) { ou = i; break; }
        if (aumid[0] && existe_au_magasin(aumid)) _snwprintf(c, MAX_PATH, L"shell:AppsFolder\\%ls", aumid); else copier(c, exe, MAX_PATH);
        if (!(t = inserer(ou, G_APPLI, L"", c))) return TRUE;
        resoudre(t); copier(t->exe, exe, MAX_PATH); copier(t->aumid, aumid, 140); m = ou;
        if (commence(c, L"shell:")) { IShellItem *x = NULL; wchar_t *n = NULL; if (SUCCEEDED(SHCreateItemFromParsingName(c, NULL, &IID_IShellItem, (void **)&x))) { if (SUCCEEDED(IShellItem_GetDisplayName(x, SIGDN_NORMALDISPLAY, &n))) { copier(t->nom, n, 80); CoTaskMemFree(n); } LIBERER(x); } }
    }
    t = &tuiles[m]; if (t->nb < 12) t->fen[t->nb++] = f;
    return TRUE;
}
static void inventaire(void) {
    int i; wchar_t ch[MAX_PATH]; WIN32_FILE_ATTRIBUTE_DATA d; inventaire_du = 0;
    chemin_liste(ch); if (!barre_essai && GetFileAttributesExW(ch, GetFileExInfoStandard, &d) && CompareFileTime(&d.ftLastWriteTime, &date_liste)) lire_liste();       /* barre.txt a été modifié */
    for (i = 0; i < nb_tuiles; i++) tuiles[i].nb = 0;
    if (exemple) { for (i = 0; i < nb_tuiles; i++) if (!wcscmp(tuiles[i].nom, L"Navigateur") || !wcscmp(tuiles[i].nom, L"Messages")) { tuiles[i].nb = 1; tuiles[i].fen[0] = tuiles[i].nom[0] == L'N' ? GetForegroundWindow() : NULL; } return; }      /* image de présentation */
    EnumWindows(noter_fenetre, 0);
    for (i = nb_tuiles - 1; i >= 0; i--) if (tuiles[i].genre == G_APPLI && !tuiles[i].epingle && !tuiles[i].nb) retirer_tuile(i);
}

/* ---------- les icônes ---------- */
static HDC dc_image(int l, int h, unsigned char **p, HBITMAP *b) { BITMAPINFO i; HDC d = CreateCompatibleDC(NULL); memset(&i, 0, sizeof i); i.bmiHeader.biSize = sizeof i.bmiHeader; i.bmiHeader.biWidth = l; i.bmiHeader.biHeight = -h; i.bmiHeader.biPlanes = 1; i.bmiHeader.biBitCount = 32; *b = CreateDIBSection(d, &i, DIB_RGB_COLORS, (void **)p, NULL, 0); if (*b) SelectObject(d, *b); return d; }
static int finir_alpha(unsigned char *p, int n) {    /* opacité absente ou couleurs pas encore multipliées : on corrige. Rend 0 si l'image est vide */
    int i, a = 0, brut = 0, rien = 1; for (i = 0; i < n; i++) { const unsigned char *q = p + i * 4; if (q[0] | q[1] | q[2] | q[3]) rien = 0; if (q[3]) a = 1; if (q[0] > q[3] || q[1] > q[3] || q[2] > q[3]) brut = 1; }
    for (i = 0; i < n; i++) { unsigned char *q = p + i * 4; if (!a) q[3] = (q[0] | q[1] | q[2]) ? 255 : 0; else if (brut) { q[0] = (unsigned char)(q[0] * q[3] / 255); q[1] = (unsigned char)(q[1] * q[3] / 255); q[2] = (unsigned char)(q[2] * q[3] / 255); } }
    return !rien;
}
/* toutes les icônes prennent la même place à l'œil : marges vides coupées, puis réduites d'un coup à leur taille exacte. Une icône carrée paraît plus grande qu'une ronde, elle est un peu réduite */
static ID2D1Bitmap1 *icone_nette(const unsigned char *p, int l, int h, int cote) {
    IWICBitmap *b = NULL; IWICBitmapClipper *c = NULL; IWICBitmapScaler *s = NULL; ID2D1Bitmap1 *r = NULL; unsigned char *d; int x, y, x0 = l, y0 = h, x1 = -1, y1 = -1, plein = 0, t, tl, th; WICRect z;
    for (y = 0; y < h; y++) for (x = 0; x < l; x++) { int a = p[(y * l + x) * 4 + 3]; if (a > 24) { x0 = min(x0, x); x1 = max(x1, x); y0 = min(y0, y); y1 = max(y1, y); } plein += a > 200; }
    if (x1 < x0) return NULL;
    z.X = x0; z.Y = y0; z.Width = x1 - x0 + 1; z.Height = y1 - y0 + 1; t = (int)(cote * (1 - .09 * max(0, min(1, ((double)plein / (z.Width * (double)z.Height) - .79) / .17))) + .5); tl = max(1, z.Width >= z.Height ? t : t * z.Width / z.Height); th = max(1, z.Width >= z.Height ? t * z.Height / z.Width : t);
    if (!(d = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (size_t)cote * cote * 4))) return NULL;
    if (SUCCEEDED(IWICImagingFactory_CreateBitmapFromMemory(wic, l, h, &GUID_WICPixelFormat32bppPBGRA, l * 4, l * h * 4, (BYTE *)p, &b)) && SUCCEEDED(IWICImagingFactory_CreateBitmapClipper(wic, &c)) && SUCCEEDED(IWICBitmapClipper_Initialize(c, (IWICBitmapSource *)b, &z)) &&
        SUCCEEDED(IWICImagingFactory_CreateBitmapScaler(wic, &s)) && SUCCEEDED(IWICBitmapScaler_Initialize(s, (IWICBitmapSource *)c, tl, th, WICBitmapInterpolationModeFant)) && SUCCEEDED(IWICBitmapScaler_CopyPixels(s, NULL, cote * 4, cote * cote * 4 - ((cote - th) / 2 * cote + (cote - tl) / 2) * 4, d + ((cote - th) / 2 * cote + (cote - tl) / 2) * 4))) r = bitmap(d, cote, cote);
    LIBERER(s); LIBERER(c); LIBERER(b); HeapFree(GetProcessHeap(), 0, d); return r;
}
static unsigned char *pixels_fichier(const wchar_t *ch, int *l, int *h) {        /* une image du disque, prête à dessiner */
    IWICBitmapDecoder *d = NULL; IWICBitmapFrameDecode *f = NULL; IWICFormatConverter *c = NULL; unsigned char *p = NULL; UINT a = 0, b = 0;
    if (SUCCEEDED(IWICImagingFactory_CreateDecoderFromFilename(wic, ch, NULL, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &d)) && SUCCEEDED(IWICBitmapDecoder_GetFrame(d, 0, &f)) && SUCCEEDED(IWICImagingFactory_CreateFormatConverter(wic, &c)) &&
        SUCCEEDED(IWICFormatConverter_Initialize(c, (IWICBitmapSource *)f, &GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, NULL, 0, WICBitmapPaletteTypeCustom)) && SUCCEEDED(IWICFormatConverter_GetSize(c, &a, &b)) && a && b && a <= 8192 && b <= 8192 && (p = HeapAlloc(GetProcessHeap(), 0, (size_t)a * b * 4)) &&
        FAILED(IWICFormatConverter_CopyPixels(c, NULL, a * 4, a * b * 4, p))) { HeapFree(GetProcessHeap(), 0, p); p = NULL; }
    LIBERER(c); LIBERER(f); LIBERER(d); *l = (int)a; *h = (int)b; return p;
}
static ID2D1Bitmap1 *icone_de_poignee(HICON ic, int cote) { unsigned char *p; HBITMAP c; HDC d = dc_image(256, 256, &p, &c); ID2D1Bitmap1 *r = NULL; if (c) { memset(p, 0, 256 * 256 * 4); DrawIconEx(d, 0, 0, ic, 256, 256, 0, NULL, DI_NORMAL); GdiFlush(); if (finir_alpha(p, 256 * 256)) r = icone_nette(p, 256, 256, cote); } DeleteDC(d); if (c) DeleteObject(c); return r; }
static ID2D1Bitmap1 *icone_windows(const wchar_t *source, const wchar_t *exe, int cote) {
    IShellItemImageFactory *f = NULL; HBITMAP b = NULL; SIZE t = { 256, 256 }; BITMAP i; ID2D1Bitmap1 *r = NULL; HICON g = NULL; SHFILEINFOW s;
    if (SUCCEEDED(SHCreateItemFromParsingName(source, NULL, &IID_IShellItemImageFactory, (void **)&f))) { if (FAILED(IShellItemImageFactory_GetImage(f, t, SIIGBF_ICONONLY | SIIGBF_BIGGERSIZEOK, &b))) b = NULL; LIBERER(f); }
    if (b && GetObjectW(b, sizeof i, &i) && i.bmWidth > 0 && i.bmWidth <= 512 && abs(i.bmHeight) > 0 && abs(i.bmHeight) <= 512) {
        int l = i.bmWidth, h = abs(i.bmHeight); unsigned char *p = HeapAlloc(GetProcessHeap(), 0, (size_t)l * h * 4); BITMAPINFO e; HDC d = GetDC(NULL); memset(&e, 0, sizeof e); e.bmiHeader.biSize = sizeof e.bmiHeader; e.bmiHeader.biWidth = l; e.bmiHeader.biHeight = -h; e.bmiHeader.biPlanes = 1; e.bmiHeader.biBitCount = 32;
        if (p && GetDIBits(d, b, 0, h, p, &e, DIB_RGB_COLORS) && finir_alpha(p, l * h)) r = icone_nette(p, l, h, cote);
        if (p) HeapFree(GetProcessHeap(), 0, p);
        ReleaseDC(NULL, d);
    }
    if (b) DeleteObject(b);
    if (!r && exe && exe[0]) { UINT id; if (PrivateExtractIconsW(exe, 0, 256, 256, &g, &id, 1, 0) == 1 && g) { r = icone_de_poignee(g, cote); DestroyIcon(g); } }
    if (!r) { memset(&s, 0, sizeof s); if (SHGetFileInfoW(source, 0, &s, sizeof s, SHGFI_ICON | SHGFI_LARGEICON) && s.hIcon) { r = icone_de_poignee(s.hIcon, cote); DestroyIcon(s.hIcon); } }
    return r ? r : icone_de_poignee(LoadIconW(NULL, (LPCWSTR)IDI_APPLICATION), cote);
}
static ID2D1Bitmap1 *charger_icone(const Tuile *t, int cote) {      /* « icones\nom.png » remplace l'icône d'une appli, pour personnaliser la barre */
    wchar_t ch[MAX_PATH], n[80], c[200]; const wchar_t *s = t->cible; unsigned char *p; int i, l, h; ID2D1Bitmap1 *r = NULL;
    for (i = 0; t->nom[i] && i < 79; i++) n[i] = wcschr(L"\\/:*?\"<>|", t->nom[i]) ? L' ' : t->nom[i];
    n[i] = 0; chemin(ch, L"%ls\\icones\\%ls.png", dossier, n);
    if (GetFileAttributesW(ch) == INVALID_FILE_ATTRIBUTES && t->exe[0]) { copier(n, fichier_de(t->exe), 80); if (finit(n, L".exe")) n[wcslen(n) - 4] = 0; chemin(ch, L"%ls\\icones\\%ls.png", dossier, n); }      /* ou le nom du programme : cmd.png */
    if (GetFileAttributesW(ch) != INVALID_FILE_ATTRIBUTES && (p = pixels_fichier(ch, &l, &h))) { r = icone_nette(p, l, h, cote); HeapFree(GetProcessHeap(), 0, p); }
    if (r) return r;
    if (!_wcsicmp(s, L"navigateur") || !_wcsicmp(s, L"explorer.exe")) s = t->exe; else if (commence(s, L"ms-settings:")) { _snwprintf(c, 199, L"shell:AppsFolder\\%ls", REGLAGES); c[199] = 0; s = c; } else if (!_wcsicmp(s, L"bureau")) s = L"shell:Desktop";
    return icone_windows(s, t->exe, cote);
}

/* ---------- carte graphique ---------- */
static void fermer_gpu_barre(void) { int i; for (i = 0; i < nb_tuiles; i++) oublier_icone(&tuiles[i]); LIBERER(dcomp); }
static int ouvrir_gpu_barre(void) {
    typedef HRESULT (WINAPI *F)(IDXGIDevice *, REFIID, void **); static const IID DEVICE = { 0xC37EA93A, 0xE7AA, 0x450D, { 0xB1, 0x6F, 0x97, 0x46, 0xCB, 0x04, 0x07, 0xF3 } }; HMODULE m; F f; IDXGIDevice *x = NULL; HRESULT hr = E_FAIL;
    if (!ouvrir_verre() || !ouvrir_encre()) return 0;
    if (mode_fenetre || dcomp) return 1;
    if ((m = LoadLibraryExW(L"dcomp.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32)) && (f = (F)(void *)GetProcAddress(m, "DCompositionCreateDevice")) && SUCCEEDED(ID3D11Device_QueryInterface(app, &IID_IDXGIDevice, (void **)&x))) { if (FAILED(hr = f(x, &DEVICE, (void **)&dcomp))) dcomp = NULL; LIBERER(x); }
    if (!dcomp) { journal(L"Barre : Windows refuse la transparence (%08lx)", hr); return 0; }
    return 1;
}
/* DirectComposition pose la barre sur l'écran avec sa transparence. Ses fonctions sont appelées par leur numéro : l'en-tête de MinGW ne convient pas au langage C. */
#define APPEL(o, n, T) ((HRESULT (STDMETHODCALLTYPE *) T)(*(void ***)(o))[n])
static int poser_chaine(Barre *b) {
    IDXGIDevice *x = NULL; IDXGIAdapter *a = NULL; IDXGIFactory2 *f = NULL; ID3D11Texture2D *t = NULL; HRESULT hr; DXGI_SWAP_CHAIN_DESC1 d; RECT r; int l, h; GetClientRect(b->vue, &r); l = max(8, r.right); h = max(8, r.bottom);
    LIBERER(b->cible); if (b->chaine) { ID3D11DeviceContext_ClearState(ctx); ID3D11DeviceContext_Flush(ctx); hr = IDXGISwapChain1_ResizeBuffers(b->chaine, 2, l, h, DXGI_FORMAT_B8G8R8A8_UNORM, 0); }
    else {
        memset(&d, 0, sizeof d); d.Width = l; d.Height = h; d.Format = DXGI_FORMAT_B8G8R8A8_UNORM; d.SampleDesc.Count = 1; d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; d.BufferCount = 2; d.Scaling = DXGI_SCALING_STRETCH; d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL; d.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
        if (SUCCEEDED(hr = ID3D11Device_QueryInterface(app, &IID_IDXGIDevice, (void **)&x)) && SUCCEEDED(hr = IDXGIDevice_GetAdapter(x, &a)) && SUCCEEDED(hr = IDXGIAdapter_GetParent(a, &IID_IDXGIFactory2, (void **)&f))) hr = IDXGIFactory2_CreateSwapChainForComposition(f, (IUnknown *)app, &d, NULL, &b->chaine);
        if (SUCCEEDED(hr)) hr = APPEL(dcomp, 6, (void *, HWND, BOOL, IUnknown **))(dcomp, b->vue, TRUE, &b->compo);      /* IDCompositionDevice::CreateTargetForHwnd */
        if (SUCCEEDED(hr)) hr = APPEL(dcomp, 7, (void *, IUnknown **))(dcomp, &b->visuel);                              /* CreateVisual */
        if (SUCCEEDED(hr)) hr = APPEL(b->visuel, 15, (void *, IUnknown *))(b->visuel, (IUnknown *)b->chaine);           /* IDCompositionVisual::SetContent */
        if (SUCCEEDED(hr)) hr = APPEL(b->compo, 3, (void *, IUnknown *))(b->compo, b->visuel);                          /* IDCompositionTarget::SetRoot */
        if (SUCCEEDED(hr)) hr = APPEL(dcomp, 3, (void *))(dcomp);                                                       /* Commit */
        LIBERER(f); LIBERER(a); LIBERER(x);
    }
    if (SUCCEEDED(hr) && SUCCEEDED(hr = IDXGISwapChain1_GetBuffer(b->chaine, 0, &IID_ID3D11Texture2D, (void **)&t))) hr = ID3D11Device_CreateRenderTargetView(app, (ID3D11Resource *)t, NULL, &b->cible);
    LIBERER(t); if (FAILED(hr)) journal(L"Barre : image refusée (%08lx)", hr);
    return SUCCEEDED(hr);
}

/* ---------- la place de chaque chose, en unités ---------- */
static int marge(const Barre *b, float u) { return (int)ceilf(u * b->k); }
static void disposer(Barre *b) {
    int i, l, h, large = b->m.right - b->m.left, sx = marge(b, COTE), sy = marge(b, AU_DESSUS); float x, pas = 52, heure = max(largeur(L"00:00", 17, 700), largeur(L"11:11", 17, 700)) + 47, avant = b->icone;
    for (;;) {                                     /* trop d'applis pour cet écran : elles se serrent */
        x = 9; for (i = 0; i < nb_tuiles; i++) { int g = tuiles[i].genre; b->w[i] = g == G_TRAIT ? 13 : g == G_HEURE ? heure + 6 : pas; b->x[i] = x; x += b->w[i]; }
        x += 9; if (x * b->k <= large - 40 * b->k || pas <= 32) break; pas -= 2;
    }
    b->l = x; b->icone = min(40, pas - 10); l = (int)(x * b->k + .5f); h = (int)(HAUT * b->k + .5f);
    b->r.left = b->m.left + (large - l) / 2; b->r.right = b->r.left + l; b->r.bottom = b->m.bottom - (int)(DESSOUS * b->k + .5f); b->r.top = b->r.bottom - h; b->sale = 1;
    if (avant != b->icone) for (i = 0; i < nb_tuiles; i++) LIBERER(tuiles[i].icone[b - barres]);
    if (b->fen) {
        RECT v; GetWindowRect(b->vue, &v); SetWindowPos(b->fen, NULL, b->r.left, b->r.top, l, h, SWP_NOACTIVATE | SWP_NOZORDER);
        if (v.left != b->r.left - sx || v.top != b->r.top - sy || v.right != b->r.right + sx || !b->chaine) { SetWindowPos(b->vue, NULL, b->r.left - sx, b->r.top - sy, l + 2 * sx, b->m.bottom - b->r.top + sy, SWP_NOACTIVATE | SWP_NOZORDER); poser_chaine(b); }
    }
}

/* ---------- dessiner ---------- */
#define BLANC 0xffffff
static const wchar_t *nom_tuile(const Tuile *t) {      /* ce que dit l'étiquette */
    static wchar_t j[80]; if (t->genre != G_HEURE) return t->nom;
    GetDateFormatEx(L"fr-FR", 0, NULL, L"dddd d MMMM", j, 79, NULL); CharUpperBuffW(j, 1); return j;
}
/* le chat : un petit dessin en gros points, endormi sur la barre ; seule sa queue bouge, une fois toutes les deux secondes */
static int chat = 1, queue;
static void dessiner_chat(const Barre *b, float x, float y) {
    static const char *const D[] = { "......................o...o.", ".....................ogo.owo", ".......oooooooo......oggowwo", "....ooowwwggggwooo..oggwwwwo", "...owwwwwggggggwwwoowwwwwwwo", "..owwwwwwwggggwwwwwowwwwwwwo", ".owwwwwwwwwwwwwwwwwoweewweeo", ".owwwwwwwwwwwwwwwwwowwwpwwwo",
        "owwwwwwwwwwwwwwwwwwsowwwwwo.", "owwswwwwwwwwwwwwwwwwsobtbo..", "owwsswwwwwwwwwwwwwwwwwwwwwoo", "owwwssswwwwwwwwwwssssswwwwwo", ".owwwwsssssssssssowwwsowwwso", "..oowwooooooooooooooooooooo.", "...owwo", "...owwo", "...owwo", "....owwo", "....owgo", ".....ogo", "......o" };
    static const struct { char c; unsigned rgb; } C[] = { { 'o', 0x262a3a }, { 'e', 0x262a3a }, { 'w', 0xfaf8f4 }, { 's', 0xced0de }, { 'g', 0x8d95ab }, { 'p', 0xff96b0 }, { 'b', 0x56aaff }, { 't', 0xffffff } };
    D2D1_MATRIX_3X2_F s = base; int c, i, j, k, u = max(1, (int)(2 * b->k + .25f)), px = (int)(x * b->k + base._31), py = (int)(y * b->k + base._32) - 14 * u; echelle(1, 0, 0); ID2D1RenderTarget_SetAntialiasMode(CIBLE, D2D1_ANTIALIAS_MODE_ALIASED);
    for (c = 0; c < 8; c++) { encrer(C[c].rgb, 1); for (j = 0; j < 21; j++) for (i = 0; D[j][i]; i++) if (D[j][i] == C[c].c) { int d = j > 16 ? queue : 0; D2D1_RECT_F r; for (k = i; D[j][k + 1] == C[c].c; k++) ; r.left = (float)(px + (i + d) * u); r.top = (float)(py + j * u); r.right = (float)(px + (k + 1 + d) * u); r.bottom = r.top + u; ID2D1RenderTarget_FillRectangle(CIBLE, &r, (ID2D1Brush *)plume); i = k; } }
    ID2D1RenderTarget_SetAntialiasMode(CIBLE, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE); base = s; ID2D1RenderTarget_SetTransform(CIBLE, &base);
}
static void dessiner_feuille(Barre *b) {
    HWND actif = GetForegroundWindow(); int i, j, n = (int)(b - barres), sx = marge(b, COTE), sy = marge(b, AU_DESSUS), cote = (int)(b->icone * b->k + .5f);
    if (!ouvrir_feuille(&b->feuille, (int)(b->l * b->k + .5f) + 2 * sx, b->m.bottom - b->r.top + sy)) return;
    for (i = 0; i < nb_tuiles; i++) if (tuiles[i].genre == G_APPLI && !tuiles[i].icone[n]) tuiles[i].icone[n] = charger_icone(&tuiles[i], cote);
    debuter(&b->feuille, b->k, (float)sx, (float)sy);
    for (i = 0; i < nb_tuiles; i++) {
        const Tuile *q = &tuiles[i]; float z = b->zoom[i], w = b->w[i], x = b->x[i], c = x + w / 2, m = HAUT / 2, e = b->appui == i && b->survol == i ? .9f : 1; wchar_t h[16];
        if (q->genre == G_TRAIT) { encrer(BLANC, .17f); pastille(c - .5f, 18, 1, 28, .5f); }
        else if (q->genre == G_DEMARRER || q->genre == G_RECHERCHE) {
            encrer(BLANC, .075f + .075f * z); pastille(c - 20 * e, m - 20 * e, 40 * e, 40 * e, 13 * e); encrer(BLANC, .96f);
            if (q->genre == G_RECHERCHE) trait(T_LOUPE, c, m, 20 * e);
            else for (j = 0; j < 4; j++) pastille(c + (j & 1 ? 1.5f : -9.1f) * e, m + (j >> 1 ? 1.5f : -9.1f) * e, 7.6f * e, 7.6f * e, 2 * e);
        } else if (q->genre == G_HEURE) {
            SYSTEMTIME s; GetLocalTime(&s); _snwprintf(h, 15, L"%02d:%02d", s.wHour, s.wMinute); encrer(BLANC, .085f + .07f * z); pastille(x + 3, 12, w - 6, 40, 14); encrer(BLANC, .92f); trait(reseau == 2 ? T_CABLE : T_WIFI, x + 24, m, 16); encrer(BLANC, .97f); ecrire(h, x + 35, m, w - 50, 17, 700, DROITE);
        } else {
            float t = b->icone * (1 + .05f * z) * e; int px = (int)(c * b->k - cote / 2.f + sx + .5f), py = (int)(m * b->k - cote / 2.f + sy + .5f);
            if (z > .01f) { encrer(BLANC, .09f * z); pastille(c - w / 2 + 1, m - 25, w - 2, 50, 15); }
            if (q->icone[n] && z < .01f && e == 1) { D2D1_MATRIX_3X2_F s = base; echelle(1, 0, 0); poser_image(q->icone[n], (float)px, (float)py, (float)cote, (float)cote, 1, 1); base = s; ID2D1RenderTarget_SetTransform(CIBLE, &base); }      /* point pour point : parfaitement nette */
            else poser_image(q->icone[n], c - t / 2, m - t / 2, t, t, 1, 0);
            if (q->nb) { int a = 0; float l; for (j = 0; j < q->nb; j++) if (q->fen[j] == actif) a = 1; l = a ? 14.f : 4.f; encrer(BLANC, a ? .95f : .6f); pastille(c - l / 2, 56.5f, l, 4, 2); }
        }
    }
    if (chat) for (i = 0; i < nb_tuiles; i++) if (tuiles[i].genre == G_HEURE) dessiner_chat(b, b->x[i] - 12, .5f);
    if (b->survol >= 0 && b->nom > .01f) { const wchar_t *s = nom_tuile(&tuiles[b->survol]); float l = largeur(s, 13, 500) + 24, c = b->x[b->survol] + b->w[b->survol] / 2, y = -37 + 4 * (1 - b->nom); encrer(0x0c0e15, .88f * b->nom); pastille(c - l / 2, y, l, 28, 10); encrer(BLANC, .16f * b->nom); contour(c - l / 2, y, l, 28, 10, 1); encrer(BLANC, .95f * b->nom); ecrire(s, c - l / 2, y + 14, l, 13, 500, CENTRE); }
    finir();
}
/* ox, oy : la place de la plaque dans l'image, en points */
static void peindre_barre(Barre *b, ID3D11RenderTargetView *cible, float ox, float oy, int effacer) {
    static const float nul[4]; const Lumiere *u = &lumieres[b - barres]; Plaque p = { b->l, HAUT, 24, 1, .34f, .36f, .66f, .15f, 1 };
    if (!u->pret) return;
    if (b->sale) { b->sale = 0; dessiner_feuille(b); }
    if (effacer) ID3D11DeviceContext_ClearRenderTargetView(ctx, cible, nul);
    poser_plaque(u, &p, cible, b->k, ox, oy, (b->r.left - b->m.left) / b->k, (b->r.top - b->m.top) / b->k); poser_feuille(&b->feuille, cible, ox - marge(b, COTE), oy - marge(b, AU_DESSUS), 1);
}

/* ---------- la barre de Windows ---------- */
static BOOL CALLBACK une_barre_windows(HWND h, LPARAM montrer) {
    wchar_t c[40] = L""; GetClassNameW(h, c, 39); if (wcscmp(c, L"Shell_TrayWnd") && wcscmp(c, L"Shell_SecondaryTrayWnd")) return TRUE;
    if (!!IsWindowVisible(h) != !!montrer) ShowWindowAsync(h, montrer ? SW_SHOWNA : SW_HIDE);
    return TRUE;
}
static void barre_windows(int montrer) { EnumWindows(une_barre_windows, montrer); }
/* les icônes du bureau : seulement cachées, jamais supprimées. Le bouton « Bureau » de la barre les remontre à la place des gadgets */
static int sans_icones, mode_icones;
static void icones_bureau(int montrer) { HWND v[2] = { 0 }, l; EnumWindows(chercher_vue, (LPARAM)v); l = v[0] ? FindWindowExW(v[0], NULL, L"SysListView32", NULL) : NULL; if (l && !!(GetWindowLongPtrW(l, GWL_STYLE) & WS_VISIBLE) != !!montrer) ShowWindowAsync(l, montrer ? SW_SHOWNA : SW_HIDE); }
/* le garde : un second exemplaire de ce programme, qui dort. Si le premier disparaît sans prévenir, il rend la barre de Windows */
static void poster_garde(void) {
    static int fait; wchar_t e[MAX_PATH], l[MAX_PATH + 40]; STARTUPINFOW s = { 0 }; PROCESS_INFORMATION p; if (fait) return; fait = 1; s.cb = sizeof s; GetModuleFileNameW(NULL, e, MAX_PATH); _snwprintf(l, MAX_PATH + 39, L"\"%ls\" --garde %lu", e, GetCurrentProcessId()); l[MAX_PATH + 39] = 0;
    if (CreateProcessW(e, l, NULL, NULL, FALSE, IDLE_PRIORITY_CLASS, NULL, NULL, &s, &p)) { CloseHandle(p.hThread); CloseHandle(p.hProcess); } else journal(L"Barre : pas de garde (%lu)", GetLastError());
}
static void reserver(Barre *b, int oui) {          /* les fenêtres agrandies s'arrêtent au-dessus de la barre */
    APPBARDATA a; int besoin = (int)((HAUT + DESSOUS + 6) * b->k), bas; memset(&a, 0, sizeof a); a.cbSize = sizeof a; a.hWnd = b->fen; a.uCallbackMessage = WM_APPBARRE;
    if (!oui) { if (b->inscrite) SHAppBarMessage(ABM_REMOVE, &a); b->inscrite = 0; return; }
    if (!b->inscrite) b->inscrite = SHAppBarMessage(ABM_NEW, &a) != 0;
    if (!b->inscrite) return;
    a.uEdge = ABE_BOTTOM; a.rc = b->m; a.rc.top = a.rc.bottom - besoin; SHAppBarMessage(ABM_QUERYPOS, &a); bas = b->m.bottom - a.rc.bottom;      /* Windows garde encore la place de sa propre barre : on ne demande que la différence */
    a.rc.top = a.rc.bottom - max(0, besoin - bas);
    if (!EqualRect(&a.rc, &b->place)) { b->place = a.rc; SHAppBarMessage(ABM_SETPOS, &a); }      /* seulement si elle change : sinon deux barres se répondraient sans fin */
}

/* ---------- ce que font les boutons ---------- */
static void touches(WORD a, WORD b) { INPUT i[4]; int n = b ? 4 : 2; memset(i, 0, sizeof i); i[0].type = i[1].type = i[2].type = i[3].type = INPUT_KEYBOARD; i[0].ki.wVk = a; if (b) { i[1].ki.wVk = i[2].ki.wVk = b; i[2].ki.dwFlags = KEYEVENTF_KEYUP; } i[n - 1].ki.wVk = a; i[n - 1].ki.dwFlags = KEYEVENTF_KEYUP; SendInput(n, i, sizeof *i); }
static DWORD WINAPI lancer_fil(void *p) { HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE); if ((INT_PTR)ShellExecuteW(NULL, NULL, p, NULL, NULL, SW_SHOWNORMAL) <= 32) PostMessageW(fen_base, WM_APPBARRE, 1, 0); if (SUCCEEDED(hr)) CoUninitialize(); HeapFree(GetProcessHeap(), 0, p); return 0; }
static void lancer(const Tuile *t) {               /* dans un fil à part : Windows peut mettre quelques secondes */
    const wchar_t *c = !_wcsicmp(t->cible, L"navigateur") ? t->exe : t->cible; wchar_t *p = HeapAlloc(GetProcessHeap(), 0, (wcslen(c) + 1) * sizeof *c); HANDLE h; if (!p) return;
    wcscpy(p, c); AllowSetForegroundWindow(ASFW_ANY); h = CreateThread(NULL, 0, lancer_fil, p, 0, NULL); if (h) CloseHandle(h); else HeapFree(GetProcessHeap(), 0, p);
}
static void changer_mode(int icones_visibles);
static void montrer_bureau(void) {                 /* d'abord le bureau ; s'il est déjà devant, les icônes prennent la place des gadgets, ou l'inverse */
    wchar_t c[40] = L""; HWND f = GetForegroundWindow(); if (f) GetClassNameW(f, c, 39);
    if (sans_icones && (!f || !wcscmp(c, L"Progman") || !wcscmp(c, L"WorkerW") || commence(c, L"CYBEROS") || commence(c, L"Shell_"))) changer_mode(!mode_icones); else touches(VK_LWIN, 'D');
}
static void montrer_fenetre(HWND f) { if (IsIconic(f)) ShowWindowAsync(f, SW_RESTORE); SetForegroundWindow(f); }
static void rendre_windows(void) { int j; windows_visible = horloge(); for (j = 0; j < nb_barres; j++) { ShowWindow(barres[j].fen, SW_HIDE); ShowWindow(barres[j].vue, SW_HIDE); barres[j].cachee = 1; } barre_windows(1); }
static void cliquer(Barre *b, int i, int neuve, int x) {
    Tuile *t = &tuiles[i]; HWND a = GetForegroundWindow(); int j;
    switch (t->genre) {
    case G_DEMARRER: touches(VK_LWIN, 0); return;
    case G_RECHERCHE: touches(VK_LWIN, 'S'); return;
    case G_HEURE: touches(VK_LWIN, x / b->k < b->x[i] + 36 ? 'A' : 'N'); return;      /* le réseau ouvre les réglages rapides, l'heure ouvre le calendrier */
    case G_APPLI:
        if (!_wcsicmp(t->cible, L"bureau")) { montrer_bureau(); return; }
        if (!t->nb || neuve) { lancer(t); return; }
        for (j = 0; j < t->nb; j++) if (t->fen[j] == a) { if (t->nb == 1) ShowWindowAsync(a, SW_MINIMIZE); else montrer_fenetre(t->fen[t->nb - 1]); return; }      /* déjà devant : on la range, ou on passe à la suivante */
        montrer_fenetre(t->fen[0]);
    }
}
static void menu(HWND f);
static void menu_tuile(Barre *b, int i) {
    HMENU m; POINT p; int r, j; Tuile *t = &tuiles[i]; wchar_t ch[MAX_PATH];
    if (t->genre == G_DEMARRER) { touches(VK_LWIN, 'X'); return; }
    if (t->genre == G_RECHERCHE) { menu(fen_base); return; }      /* le clic droit sur la loupe ouvre directement les réglages de CYBEROS */
    m = CreatePopupMenu();
    if (t->genre == G_APPLI) {
        AppendMenuW(m, MF_STRING, 1, t->nb ? L"Ouvrir une autre fenêtre" : L"Ouvrir"); AppendMenuW(m, MF_STRING, 2, t->epingle ? L"Retirer de la barre" : L"Garder dans la barre");
        if (t->epingle) { if (i && tuiles[i - 1].epingle) AppendMenuW(m, MF_STRING, 3, L"Déplacer à gauche"); if (i + 1 < nb_tuiles && tuiles[i + 1].epingle) AppendMenuW(m, MF_STRING, 4, L"Déplacer à droite"); }
        if (t->nb) AppendMenuW(m, MF_STRING, 5, t->nb > 1 ? L"Fermer toutes les fenêtres" : L"Fermer la fenêtre");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    }
    if (t->genre == G_HEURE) { AppendMenuW(m, MF_STRING, 10, L"Son, réseau et réglages rapides"); AppendMenuW(m, MF_STRING, 11, L"Calendrier et notifications"); AppendMenuW(m, MF_SEPARATOR, 0, NULL); }
    AppendMenuW(m, MF_STRING, 6, L"Gestionnaire des tâches"); AppendMenuW(m, MF_STRING, 7, L"Modifier la liste des applis"); AppendMenuW(m, MF_STRING, 8, L"Montrer la barre de Windows un moment"); AppendMenuW(m, MF_STRING, 9, L"Enlever la barre CYBEROS"); AppendMenuW(m, MF_SEPARATOR, 0, NULL); AppendMenuW(m, MF_STRING, 12, L"Fonds, gadgets et réglages…");
    GetCursorPos(&p); SetForegroundWindow(fen_base); r = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | TPM_CENTERALIGN, p.x, b->r.top - (int)(4 * b->k), 0, fen_base, NULL); PostMessageW(fen_base, WM_NULL, 0, 0); DestroyMenu(m);
    if (i >= nb_tuiles) return;
    t = &tuiles[i];
    if (r == 1) lancer(t);
    else if (r == 2) { if (t->epingle) t->epingle = 0; else { wchar_t n[80], c[MAX_PATH]; wcscpy(n, t->nom); wcscpy(c, t->cible); epingler(n, c); } ecrire_liste(); inventaire_du = 1; }
    else if (r == 3 || r == 4) { int o = i + (r == 3 ? -1 : 1); Tuile g = tuiles[i]; tuiles[i] = tuiles[o]; tuiles[o] = g; ecrire_liste(); inventaire_du = 1; }
    else if (r == 5) for (j = 0; j < t->nb; j++) PostMessageW(t->fen[j], WM_SYSCOMMAND, SC_CLOSE, 0);
    else if (r == 6) ShellExecuteW(NULL, NULL, L"taskmgr.exe", NULL, NULL, SW_SHOWNORMAL);
    else if (r == 7) { chemin_liste(ch); ShellExecuteW(NULL, L"open", L"notepad.exe", ch, NULL, SW_SHOWNORMAL); }
    else if (r == 8) rendre_windows();
    else if (r == 12) menu(fen_base);
    else if (r == 10) touches(VK_LWIN, 'A'); else if (r == 11) touches(VK_LWIN, 'N');
    else if (r == 9) { barre = 0; garder_reglages(); refaire = 1; prevenir(L"La barre CYBEROS est enlevée. Pour la remettre : l’icône de CYBEROS, près de l’horloge."); }
}
static int tuile_sous(const Barre *b, int x) { float u = x / b->k; int i; for (i = 0; i < nb_tuiles; i++) if (u >= b->x[i] && u < b->x[i] + b->w[i]) return tuiles[i].genre == G_TRAIT ? -1 : i; return -1; }
static void survoler(Barre *b, int i) { if (i == b->survol) return; if (b->survol < 0 || i < 0) b->nom = 0; b->survol = i; b->depuis = horloge(); b->sale = 1; }
static void survoler_essai(int x, int y) {        /* dans la fenêtre d'essai, la souris éclaire aussi les boutons */
    Barre *b = &barres[0]; if (!nb_barres) return;
    survoler(b, y >= b->r.top - b->m.top && y < b->r.bottom - b->m.top ? tuile_sous(b, x - (int)(b->r.left - b->m.left)) : -1);
}
static LRESULT CALLBACK fen_barre(HWND f, UINT m, WPARAM w, LPARAM l) {
    int i; Barre *b = NULL; for (i = 0; i < nb_barres; i++) if (barres[i].fen == f) b = &barres[i];
    if (!b) return DefWindowProcW(f, m, w, l);
    switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_MOUSEMOVE: { TRACKMOUSEEVENT e = { sizeof e, TME_LEAVE, f, 0 }; if (b->survol < 0) TrackMouseEvent(&e); survoler(b, tuile_sous(b, (short)LOWORD(l))); return 0; }
    case WM_MOUSELEAVE: b->appui = -1; survoler(b, -1); return 0;
    case WM_LBUTTONDOWN: case WM_MBUTTONDOWN: b->appui = tuile_sous(b, (short)LOWORD(l)); b->sale = 1; return 0;
    case WM_LBUTTONUP: case WM_MBUTTONUP: i = tuile_sous(b, (short)LOWORD(l)); if (i >= 0 && i == b->appui) cliquer(b, i, m == WM_MBUTTONUP || GetKeyState(VK_SHIFT) < 0, (short)LOWORD(l)); b->appui = -1; b->sale = 1; return 0;
    case WM_RBUTTONUP: i = tuile_sous(b, (short)LOWORD(l)); if (i >= 0) menu_tuile(b, i); return 0;
    case WM_MOUSEWHEEL: { POINT p = { (short)LOWORD(l), (short)HIWORD(l) }; ScreenToClient(f, &p); i = tuile_sous(b, p.x); if (i >= 0 && tuiles[i].genre == G_HEURE) touches((short)HIWORD(w) > 0 ? VK_VOLUME_UP : VK_VOLUME_DOWN, 0); return 0; }      /* la molette règle le son */
    case WM_DROPFILES: { HDROP d = (HDROP)w; UINT n = DragQueryFileW(d, 0xffffffff, NULL, 0), j; int s = 0; wchar_t c[MAX_PATH]; for (j = 0; j < n && j < 20; j++) if (DragQueryFileW(d, j, c, MAX_PATH)) s |= epingler(L"", c); DragFinish(d); if (s) { ecrire_liste(); inventaire_du = 1; } return 0; }
    case WM_APPBARRE: if (w == ABN_FULLSCREENAPP) inventaire_du = 1; else if (w == ABN_POSCHANGED && b->inscrite) reserver(b, 1); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_CLOSE: return 0;
    }
    return DefWindowProcW(f, m, w, l);
}

/* ---------- ouvrir, tenir à jour, fermer ---------- */
static void fermer_barres(void) {
    int i; if (!nb_barres) return;
    for (i = 0; i < nb_barres; i++) { Barre *b = &barres[i]; HWND f = b->fen, v = b->vue; if (f) reserver(b, 0); LIBERER(b->cible); LIBERER(b->visuel); LIBERER(b->compo); LIBERER(b->chaine); fermer_feuille(&b->feuille); b->fen = b->vue = NULL; if (f) DestroyWindow(f); if (v) DestroyWindow(v); }
    if (dcomp) APPEL(dcomp, 3, (void *))(dcomp);
    nb_barres = 0; windows_visible = 0; if (!mode_fenetre) { DeregisterShellHookWindow(fen_base); barre_windows(1); }
}
static void voir_reseau(void) {                    /* dessin du sans-fil ou du câble, selon la connexion utilisée */
    typedef DWORD (WINAPI *F1)(DWORD, DWORD *); typedef DWORD (WINAPI *F2)(MIB_IFROW *); static F1 f1; static F2 f2; static int cherche; DWORD n = 0; MIB_IFROW r; int a = reseau, i;
    if (!cherche) { HMODULE m = LoadLibraryExW(L"iphlpapi.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32); cherche = 1; if (m) { f1 = (F1)(void *)GetProcAddress(m, "GetBestInterface"); f2 = (F2)(void *)GetProcAddress(m, "GetIfEntry"); } }
    if (f1 && f2 && !f1(0x08080808, &n)) { memset(&r, 0, sizeof r); r.dwIndex = n; if (!f2(&r)) reseau = r.dwType == 71 ? 1 : 2; }
    if (a != reseau) for (i = 0; i < nb_barres; i++) barres[i].sale = 1;
}
static void ouvrir_barres(void) {
    HINSTANCE in = GetModuleHandleW(NULL); static int pret; int i;
    if (!barre || !app || !ouvrir_gpu_barre()) return;
    if (!pret) { WNDCLASSW c; pret = 1; memset(&c, 0, sizeof c); c.lpfnWndProc = fen_barre; c.hInstance = in; c.lpszClassName = L"CYBEROS Barre"; c.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW); c.hbrBackground = GetStockObject(BLACK_BRUSH); RegisterClassW(&c); msg_coque = RegisterWindowMessageW(L"SHELLHOOK"); lire_liste(); }
    inventaire(); minute = -1; if (!mode_fenetre || sortie_image[0]) voir_reseau();
    for (i = 0; i < nb_ecrans; i++) {
        Barre *b = &barres[i]; memset(b, 0, sizeof *b); b->survol = b->appui = -1; b->m = ecrans[i].r; nb_barres = i + 1; b->k = mode_fenetre ? lumieres[i].k : lumieres[i].u;
        if (!mode_fenetre) {
            b->moniteur = MonitorFromRect(&b->m, MONITOR_DEFAULTTONEAREST); b->cachee = 1;
            b->vue = CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE, L"CYBEROS Barre", L"Barre CYBEROS", WS_POPUP, b->m.left + 50, b->m.bottom - 100, 100, 80, NULL, NULL, in, NULL);
            b->fen = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_ACCEPTFILES, L"CYBEROS Barre", L"Barre CYBEROS", WS_POPUP, b->m.left + 50, b->m.bottom - 100, 100, 80, NULL, NULL, in, NULL);
            if (!b->fen || !b->vue) { journal(L"Barre %d : fenêtre refusée (%lu)", i + 1, GetLastError()); fermer_barres(); return; }
            SetLayeredWindowAttributes(b->fen, 0, 1, LWA_ALPHA); SetLayeredWindowAttributes(b->vue, 0, 255, LWA_ALPHA);      /* presque transparente, mais elle reçoit la souris */
        }
        disposer(b); if (!mode_fenetre && !b->cible) { fermer_barres(); return; }
        b->cachee = !mode_fenetre;
    }
    if (!mode_fenetre) { RegisterShellHookWindow(fen_base); poster_garde(); barre_windows(0); for (i = 0; i < nb_barres; i++) reserver(&barres[i], 1); }
    peindre = 1; journal(L"Barre en place sur %d écran(s), %d éléments", nb_barres, nb_tuiles);
    if (sortie_image[0]) for (i = 0; i < nb_tuiles; i++) if (tuiles[i].genre == G_APPLI) journal(L"   %ls | %ls | %ls | %ls | %d", tuiles[i].nom, tuiles[i].cible, tuiles[i].exe, tuiles[i].aumid, tuiles[i].nb);
}
static HMONITOR ecran_plein(void) {                /* l'écran qu'un jeu ou un film occupe en entier */
    HWND f = GetForegroundWindow(); return plein_ecran() ? MonitorFromWindow(f, MONITOR_DEFAULTTONEAREST) : NULL;
}
static void cacher_barre(Barre *b, int c) {
    b->cachee = c; if (c) { b->survol = b->appui = -1; b->nom = 0; ShowWindow(b->fen, SW_HIDE); ShowWindow(b->vue, SW_HIDE); return; }
    ShowWindow(b->vue, SW_SHOWNOACTIVATE); SetWindowPos(b->vue, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); ShowWindow(b->fen, SW_SHOWNOACTIVATE); SetWindowPos(b->fen, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); b->sale = 1;
}
/* appelé à chaque tour de la boucle : dessine les barres qui en ont besoin, et rend l'heure du prochain passage utile */
static double barres_tour(double t) {
    static double der_verif; static int tours; double apres = t + 60; int i, j, m; SYSTEMTIME s;
    if (!nb_barres) return apres;
    if (relire && t >= relire) { relire = 0; inventaire_du = 1; } else if (inventaire_du && !relire) relire = t + .5;      /* une fenêtre toute neuve n'a pas encore son titre : on regarde deux fois */
    if (inventaire_du || t - der_verif > 1) {
        int f = inventaire_du, n = nb_tuiles; HMONITOR p = mode_fenetre ? NULL : ecran_plein(); der_verif = t;
        if (f) { inventaire(); for (i = 0; i < nb_barres; i++) { if (n != nb_tuiles) { memset(barres[i].zoom, 0, sizeof barres[i].zoom); barres[i].survol = barres[i].appui = -1; } disposer(&barres[i]); } }
        if (windows_visible) {                     /* la barre de Windows s'efface quand la souris n'y est plus depuis 4 secondes */
            POINT c; HWND h; wchar_t k[40] = L""; GetCursorPos(&c); h = WindowFromPoint(c); if (h) GetClassNameW(GetAncestor(h, GA_ROOT), k, 39);
            if (commence(k, L"Shell_") || commence(k, L"Xaml") || commence(k, L"TopLevelWindowForOverflow") || !wcscmp(k, L"NotifyIconOverflowWindow") || !wcscmp(k, L"#32768")) windows_visible = t; else if (t - windows_visible > 4) windows_visible = 0;
        }
        for (i = 0; i < nb_barres && !mode_fenetre; i++) { Barre *b = &barres[i]; int c = windows_visible || (p && p == b->moniteur); if (c != b->cachee || !!IsWindowVisible(b->fen) == c) cacher_barre(b, c); }
        if (!mode_fenetre && !windows_visible) barre_windows(0);      /* l'explorateur la remontre parfois tout seul */
        if (!mode_fenetre && !(++tours % 20)) voir_reseau();
    }
    apres = der_verif + 1; if (relire) apres = min(apres, relire); GetLocalTime(&s); m = s.wHour * 60 + s.wMinute;
    if (m != minute) { minute = m; for (i = 0; i < nb_barres; i++) barres[i].sale = 1; }
    if (chat && !mode_fenetre) { static double der; if (t - der >= 2 || t < der) { der = t; queue ^= 1; for (i = 0; i < nb_barres; i++) if (!barres[i].cachee) barres[i].sale = 1; } apres = min(apres, der + 2); }
    for (i = 0; i < nb_barres; i++) {
        Barre *b = &barres[i]; float d = (float)min(.1, t - b->t), v; int bouge = 0; if (b->cachee) { b->t = t; continue; }
        for (j = 0; j < nb_tuiles; j++) { float c = b->survol == j ? 1.f : 0.f, e = c - b->zoom[j]; if (e > .01f || e < -.01f) { b->zoom[j] += e * (1 - expf(-d / .045f)); bouge = 1; } else b->zoom[j] = c; }
        v = b->survol >= 0 && b->appui < 0 && (b->nom > 0 || t - b->depuis > .3) ? 1.f : 0.f; if (b->survol >= 0 && !v && b->appui < 0) apres = min(apres, b->depuis + .31);      /* l'étiquette attend un peu la première fois */
        if (v > b->nom + .01f) { b->nom += (v - b->nom) * (1 - expf(-max(d, .008f) / .05f)); bouge = 1; } else if (b->nom != v) { b->nom = v; b->sale = 1; }
        if (bouge) b->sale = 1;
        if ((b->sale || b->lumiere) && !mode_fenetre && b->cible && lumieres[i].pret) { b->lumiere = 0; peindre_barre(b, b->cible, (float)marge(b, COTE), (float)marge(b, AU_DESSUS), 1); IDXGISwapChain1_Present(b->chaine, 0, 0); }
        else if (b->sale && mode_fenetre) peindre = 1;
        b->t = t; if (bouge) apres = min(apres, t + 1 / 60.);
    }
    return apres;
}
