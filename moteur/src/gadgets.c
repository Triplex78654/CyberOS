/* Les gadgets : des cartes de verre posées sur le fond, sous toutes les fenêtres. Elles sont dessinées dans l'image du fond elle-même :
   pas de fenêtre en plus à afficher, donc rien à payer en jeu, et rien ne passe jamais par-dessus une appli.
   Une fenêtre invisible de la taille de chaque carte reçoit la souris : clic, glisser pour la déplacer, clic droit pour le menu.
   gadgets.txt garde leur place, semaine.txt garde les cœurs de la semaine, le dossier « photos » donne les deux photos.
   Les places sont en unités d'écran, depuis le bord gauche, ou depuis le bord droit si le nombre est négatif. */
typedef struct Gadget Gadget;
struct Gadget {
    const wchar_t *cle, *nom; float l, h; int plaque; double rythme; float x0, y0; void (*dessin)(Gadget *); int (*clic)(Gadget *, float, float);
    int montre, sale, survol, jamais; float x, y, sx, sy; double der; Feuille f; HWND fen;
};
static int gadgets /* 0 : aucun, sinon le numéro de l'écran qui les porte */, ecran_g, gadgets_ouverts, a_voir, gadget_pris = -1, a_bouge; static POINT depart; static float pris_x, pris_y;
static ID2D1Bitmap1 *petite_image(const wchar_t *ch, int cote, int *l, int *h);
static void dessin_horloge(Gadget *), dessin_musique(Gadget *), dessin_semaine(Gadget *), dessin_lune(Gadget *), dessin_processeur(Gadget *), dessin_carte(Gadget *), dessin_memoire(Gadget *), dessin_photos(Gadget *), dessin_encoche(Gadget *);
static int clic_musique(Gadget *, float, float), clic_semaine(Gadget *, float, float), clic_machine(Gadget *, float, float), clic_photos(Gadget *, float, float);
enum { HORLOGE, MUSIQUE, SEMAINE, PHOTOS, LUNE, PROCESSEUR, CARTE, MEMOIRE, ENCOCHE, NB_GADGETS };
#define AU_MILIEU 5000.f
static Gadget cartes[NB_GADGETS] = {
    { L"horloge", L"Horloge", 334, 157, 1, 0, 48, 48, dessin_horloge, NULL, 1, 0, 0, 0, 0, 0, 0, 0, 0, { 0 }, NULL },
    { L"musique", L"Musique", 334, 263, 1, 1, 48, 221, dessin_musique, clic_musique, 1, 0, 0, 0, 0, 0, 0, 0, 0, { 0 }, NULL },
    { L"semaine", L"Semaine", 334, 190, 1, 0, 48, 500, dessin_semaine, clic_semaine, 1, 0, 0, 0, 0, 0, 0, 0, 0, { 0 }, NULL },
    { L"photos", L"Photos", 320, 272, 0, 0, -44, 40, dessin_photos, clic_photos, 1, 0, 0, 0, 0, 0, 0, 0, 0, { 0 }, NULL },
    { L"lune", L"Lune", 159, 188, 1, 0, -223, 326, dessin_lune, NULL, 1, 0, 0, 0, 0, 0, 0, 0, 0, { 0 }, NULL },
    { L"processeur", L"Processeur", 159, 188, 1, 2, -48, 326, dessin_processeur, clic_machine, 1, 0, 0, 0, 0, 0, 0, 0, 0, { 0 }, NULL },
    { L"carte", L"Carte graphique", 159, 188, 1, 2, -223, 530, dessin_carte, clic_machine, 1, 0, 0, 0, 0, 0, 0, 0, 0, { 0 }, NULL },
    { L"memoire", L"Mémoire", 159, 188, 1, 2, -48, 530, dessin_memoire, clic_machine, 1, 0, 0, 0, 0, 0, 0, 0, 0, { 0 }, NULL },
    { L"encoche", L"Musique en haut de l’écran", 190, 32, 0, 0, AU_MILIEU, 0, dessin_encoche, clic_musique, 1, 0, 0, 0, 0, 0, 0, 0, 0, { 0 }, NULL },
};
static const Ecran *ecran_gadgets(void) { return &ecrans[ecran_g]; }      /* l'écran principal est toujours le premier */
static float gauche_de(const Gadget *g) { const Lumiere *u = &lumieres[ecran_g]; float x = g->x == AU_MILIEU ? (u->l - g->l) / 2 : g->x < 0 ? u->l + g->x - g->l : g->x; return max(0, min(x, u->l - g->l)); }
static float haut_de(const Gadget *g) { const Lumiere *u = &lumieres[ecran_g]; return max(0, min(g->y, u->h - g->h)); }

/* ---------- l'heure ---------- */
static void dessin_horloge(Gadget *g) {
    SYSTEMTIME s; wchar_t h[16], j[80]; (void)g; GetLocalTime(&s); _snwprintf(h, 15, L"%02d:%02d", s.wHour, s.wMinute); GetDateFormatEx(L"fr-FR", 0, NULL, L"dddd d MMMM", j, 79, NULL); CharUpperBuffW(j, 1);
    encrer(BLANC, .05f); points(h, 29.4f, 25.4f, 9.3f, 9.8f, 1); encrer(BLANC, .97f); points(h, 31, 27, 9.3f, 6.6f, 1); encrer(BLANC, .92f); ecrire(j, 31, 124, 280, 15.5f, 500, GAUCHE);
}

/* ---------- la machine ---------- */
typedef struct { int present, valeur; } Capteur;
typedef struct { int taille; Capteur c[256]; } Releve;
static struct { int cpu, gpu, ram, degres, watts; double ram_go, total_go; } machine = { 0, -1, 0, 0, 0, 0, 0 };
static void *__stdcall memoire_adl(int n) { return HeapAlloc(GetProcessHeap(), 0, (size_t)n); }
/* la carte AMD : activité, température et puissance, lues dans le pilote par la bibliothèque publique d'AMD. Lecture seule */
static void lire_carte(void) {
    typedef int (*Creer)(void *(__stdcall *)(int), int, void **); typedef int (*Nombre)(void *, int *); typedef int (*Lire)(void *, int, Releve *); static Lire lu; static void *x; static int carte = -2; static Releve r; int i, nb = 0;
    if (carte == -2) {
        HMODULE d = LoadLibraryExW(L"atiadlxx.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32); Creer c; Nombre n; carte = -1; if (!d) return;
        c = (Creer)(void *)GetProcAddress(d, "ADL2_Main_Control_Create"); n = (Nombre)(void *)GetProcAddress(d, "ADL2_Adapter_NumberOfAdapters_Get"); lu = (Lire)(void *)GetProcAddress(d, "ADL2_New_QueryPMLogData_Get"); if (!c || !n || !lu || c(memoire_adl, 1, &x) || n(x, &nb)) return;
        for (i = 0; i < nb && carte < 0; i++) { memset(&r, 0, sizeof r); r.taille = sizeof r; if (!lu(x, i, &r) && r.c[19].present) carte = i; }
    }
    if (carte < 0) return;
    memset(&r, 0, sizeof r); r.taille = sizeof r; if (lu(x, carte, &r)) { machine.gpu = -1; return; }
    machine.gpu = max(0, min(100, r.c[19].valeur)); machine.degres = r.c[8].present ? r.c[8].valeur : 0; machine.watts = r.c[23].present ? r.c[23].valeur : 0;
}
static void lire_machine(void) {
    static const int E[] = { 6, 3, 38, 0, 35 }; if (exemple) { machine.cpu = E[0]; machine.gpu = E[1]; machine.ram = E[2]; machine.degres = E[3]; machine.watts = E[4]; machine.ram_go = 12.2; machine.total_go = 32; return; }
    static ULONGLONG a0, b0; FILETIME i, k, u; ULONGLONG a, b; MEMORYSTATUSEX m; m.dwLength = sizeof m;
    if (GetSystemTimes(&i, &k, &u)) { a = ((ULONGLONG)i.dwHighDateTime << 32) + i.dwLowDateTime; b = ((ULONGLONG)k.dwHighDateTime << 32) + k.dwLowDateTime + ((ULONGLONG)u.dwHighDateTime << 32) + u.dwLowDateTime; if (b0 && b > b0) machine.cpu = (int)(100.5 - 100. * (double)(a - a0) / (double)(b - b0)); a0 = a; b0 = b; machine.cpu = max(0, min(100, machine.cpu)); }
    if (GlobalMemoryStatusEx(&m)) { machine.ram = (int)m.dwMemoryLoad; machine.total_go = m.ullTotalPhys / 1073741824.; machine.ram_go = machine.total_go - m.ullAvailPhys / 1073741824.; }
    lire_carte();
}
/* la même forme pour toutes les petites cartes : un dessin en haut, un nom, une précision */
static void legende(const wchar_t *nom, const wchar_t *detail) { float t = 14.5f; while (t > 11 && largeur(nom, t, 600) > 143) t -= .5f; encrer(BLANC, .96f); ecrire(nom, 6, 145, 147, t, 600, CENTRE); encrer(BLANC, .62f); ecrire(detail, 6, 165, 147, 12.5f, 400, CENTRE); }
static void jauge(int v, const wchar_t *nom, const wchar_t *detail) {
    wchar_t s[8]; float pas = 7.2f, d = 5.1f, l; if (v < 0) wcscpy(s, L"--"); else _snwprintf(s, 7, L"%d%%", v);
    while ((l = points(s, 0, 0, pas, d, 0)) > 113) { pas -= .2f; d = pas * .71f; }
    encrer(BLANC, .05f); points(s, 79.5f - l / 2 - 1.4f, 35.6f, pas, d + 2.8f, 1); encrer(BLANC, .97f); points(s, 79.5f - l / 2, 37, pas, d, 1);
    encrer(BLANC, .15f); pastille(20, 108, 119, 4, 2); if (v > 0) { encrer(BLANC, .92f); pastille(20, 108, max(4, 1.19f * v), 4, 2); }
    legende(nom, detail);
}
static void dessin_processeur(Gadget *g) { (void)g; jauge(machine.cpu, L"Processeur", machine.cpu < 25 ? L"Tranquille" : machine.cpu < 60 ? L"Au travail" : machine.cpu < 90 ? L"Bien occupé" : L"À fond"); }
static void dessin_carte(Gadget *g) { wchar_t s[48] = L"Non lue"; (void)g; if (machine.gpu >= 0) { if (machine.degres && machine.watts) _snwprintf(s, 47, L"%d °C, %d W", machine.degres, machine.watts); else if (machine.watts) _snwprintf(s, 47, L"%d W", machine.watts); else wcscpy(s, L"Radeon"); } jauge(machine.gpu, L"Carte graphique", s); }
static void dessin_memoire(Gadget *g) { wchar_t s[48]; (void)g; _snwprintf(s, 47, L"%.0f Go sur %.0f", machine.ram_go, machine.total_go); jauge(machine.ram, L"Mémoire", s); }
static int clic_machine(Gadget *g, float x, float y) { (void)g; (void)x; (void)y; ShellExecuteW(NULL, NULL, L"taskmgr.exe", NULL, NULL, SW_SHOWNORMAL); return 0; }

/* ---------- la lune ---------- */
/* l'angle entre la lune et le soleil, en degrés (0 : nouvelle, 180 : pleine). Formules courtes de l'Astronomical Almanac, justes à un demi-degré près */
static double elongation(double j) {
    const double R = 3.14159265358979 / 180; double T = j / 36525, g = (357.528 + .9856003 * j) * R, s = 280.460 + .9856474 * j + 1.915 * sin(g) + .020 * sin(2 * g), m, d;
    m = 218.32 + 481267.881 * T + 6.29 * sin((135.0 + 477198.87 * T) * R) - 1.27 * sin((259.3 - 413335.36 * T) * R) + .66 * sin((235.7 + 890534.22 * T) * R) + .21 * sin((269.9 + 954397.74 * T) * R) - .19 * sin((357.5 + 35999.05 * T) * R) - .11 * sin((186.5 + 966404.03 * T) * R);
    d = fmod(m - s, 360); return d < 0 ? d + 360 : d;
}
static double jour_astro(void) { FILETIME f; GetSystemTimeAsFileTime(&f); return (((double)f.dwHighDateTime * 4294967296. + f.dwLowDateTime) / 1e7 - 12591201600.) / 86400; }      /* jours depuis le 1er janvier 2000 à midi */
static ID2D1Bitmap1 *peindre_lune(int cote, double d) {       /* la carte de la NASA, éclairée par le soleil du bon côté */
    wchar_t ch[MAX_PATH]; int cl = 0, chh = 0, x, y; unsigned char *m, *p; double R = 3.14159265358979, sx = sin(d * R / 180), sz = -cos(d * R / 180); ID2D1Bitmap1 *b; float r = cote / 2.f;
    chemin(ch, L"%ls\\images\\lune.jpg", dossier); m = pixels_fichier(ch, &cl, &chh); if (!(p = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (size_t)cote * cote * 4))) { if (m) HeapFree(GetProcessHeap(), 0, m); return NULL; }
    for (y = 0; y < cote; y++) for (x = 0; x < cote; x++) {
        double a = (x + .5 - r) / r, e = (y + .5 - r) / r, q = a * a + e * e, z, l, v = .7, bord = (1 - sqrt(q)) * r + .5; unsigned char *o = p + (y * cote + x) * 4; int c; if (bord <= 0) continue;
        if (q > .9999) { double n = sqrt(q) * 1.0001; a /= n; e /= n; q = .9998; }
        z = sqrt(1 - q); l = a * sx + z * sz; if (m) { double u = (.5 + atan2(a, z) / (2 * R)) * cl - .5, w = (.5 + asin(e) / R) * chh - .5, fu, fw; int i = (int)floor(u), k = (int)floor(w), i1, k1; fu = u - i; fw = w - k; i = max(0, min(cl - 1, i)); k = max(0, min(chh - 1, k)); i1 = min(cl - 1, i + 1); k1 = min(chh - 1, k + 1);
#define V(X, Y) (m[((Y) * cl + (X)) * 4 + 1] / 255.)
            v = (V(i, k) * (1 - fu) + V(i1, k) * fu) * (1 - fw) + (V(i, k1) * (1 - fu) + V(i1, k1) * fu) * fw; }
#undef V
        v = pow(v, 1.7) * 2.5; l = l < -.03 ? 0 : min(1, (l + .03) / .3); l = l * l * (3 - 2 * l); l = .03 + .97 * l * (.8 + .2 * z); c = (int)(255 * pow(min(1, v * l), 1 / 1.35) + .5); bord = min(1, bord);
        o[0] = (unsigned char)(min(255, c * 1.01) * bord); o[1] = (unsigned char)(c * bord); o[2] = (unsigned char)(c * .99 * bord); o[3] = (unsigned char)(255 * bord);
    }
    b = bitmap(p, cote, cote); HeapFree(GetProcessHeap(), 0, p); if (m) HeapFree(GetProcessHeap(), 0, m); return b;
}
static ID2D1Bitmap1 *img_lune; static int cote_lune; static double phase_lune = -9;
static void dessin_lune(Gadget *g) {
    static const wchar_t *const N[] = { L"Nouvelle lune", L"Premier croissant", L"Premier quartier", L"Gibbeuse croissante", L"Pleine lune", L"Gibbeuse décroissante", L"Dernier quartier", L"Dernier croissant" };
    double j = jour_astro(), d = elongation(j), q = j, a = d, b; int c = (int)(106 * lumieres[0].k + .5f), n, k; wchar_t s[60]; (void)g;
    if (!img_lune || cote_lune != c || fabs(d - phase_lune) > .5) { LIBERER(img_lune); img_lune = peindre_lune(c, d); cote_lune = c; phase_lune = d; }
    for (n = 0; n < 24 * 31; n++) { q += 1 / 24.; b = elongation(q); if (a < 180 && b >= 180) break; a = b; }
    n = (int)(q - j + .5); k = d < 6 || d > 354 ? 0 : d < 84 ? 1 : d < 96 ? 2 : d < 174 ? 3 : d < 186 ? 4 : d < 264 ? 5 : d < 276 ? 6 : 7;
    if (k == 4) wcscpy(s, L"Belle nuit à regarder"); else if (n <= 1) wcscpy(s, L"Pleine demain"); else _snwprintf(s, 59, L"Pleine dans %d jours", n);
    poser_image(img_lune, 79.5f - 53, 20, 106, 106, 1, 0); legende(N[k], s);
}

/* ---------- la semaine ---------- */
static struct { wchar_t nom[3][40]; unsigned char fait[3][7]; int lundi; } semaine; static FILETIME date_semaine;
static int lundi_courant(int *aujourdhui) { SYSTEMTIME s; FILETIME f; ULONGLONG t; int j; GetLocalTime(&s); SystemTimeToFileTime(&s, &f); t = ((ULONGLONG)f.dwHighDateTime << 32) + f.dwLowDateTime; j = (int)(t / 864000000000ULL); *aujourdhui = j % 7; return j - j % 7; }      /* le 1er janvier 1601 était un lundi */
static void dater_semaine(void) { wchar_t ch[MAX_PATH]; WIN32_FILE_ATTRIBUTE_DATA d; chemin(ch, L"%ls\\semaine.txt", dossier); if (GetFileAttributesExW(ch, GetFileExInfoStandard, &d)) date_semaine = d.ftLastWriteTime; }
static void ecrire_semaine(void) {
    wchar_t ch[MAX_PATH]; char t[1200]; int i, j, n; HANDLE h; DWORD e; if (exemple || mode_fenetre) return;
    n = sprintf(t, "# Trois choses à faire chaque jour : change leur nom ici. Un point : pas fait, un x : fait, du lundi au dimanche.\r\nsemaine = %d\r\n", semaine.lundi);
    for (i = 0; i < 3; i++) { char a[160]; a[0] = 0; WideCharToMultiByte(CP_UTF8, 0, semaine.nom[i], -1, a, 159, NULL, NULL); n += sprintf(t + n, "%s | ", a); for (j = 0; j < 7; j++) t[n++] = semaine.fait[i][j] ? 'x' : '.'; t[n++] = '\r'; t[n++] = '\n'; }
    chemin(ch, L"%ls\\semaine.txt", dossier); h = CreateFileW(ch, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL); if (h != INVALID_HANDLE_VALUE) { WriteFile(h, t, n, &e, NULL); CloseHandle(h); } dater_semaine();
}
static void lire_semaine(void) {
    static const wchar_t *const N[] = { L"Projet", L"Sport", L"Lecture" }; static const char *const E[] = { "xx.xx..", "x.x.x..", "xxxxx.." }; wchar_t ch[MAX_PATH]; char *d, *l; int i, j, k, n = 0;
    memset(&semaine, 0, sizeof semaine); semaine.lundi = lundi_courant(&j); for (i = 0; i < 3; i++) wcscpy(semaine.nom[i], N[i]);
    if (exemple) { for (i = 0; i < 3; i++) for (k = 0; k < 7; k++) semaine.fait[i][k] = E[i][k] == 'x'; return; }
    chemin(ch, L"%ls\\semaine.txt", dossier); if (!(d = lire(ch, NULL))) { ecrire_semaine(); return; }
    k = semaine.lundi; l = (unsigned char)d[0] == 0xEF ? d + 3 : d;
    for (l = strtok(l, "\r\n"); l && n < 3; l = strtok(NULL, "\r\n")) { char *p, *q; if (*l == '#' || sscanf(l, "semaine = %d", &k) == 1 || !(p = strchr(l, '|'))) continue; for (q = p; q > l && q[-1] == ' '; q--) ; *q = 0; memset(semaine.nom[n], 0, sizeof semaine.nom[n]); MultiByteToWideChar(CP_UTF8, 0, l, -1, semaine.nom[n], 39); for (p++; *p == ' '; p++) ; for (j = 0; j < 7 && p[j]; j++) semaine.fait[n][j] = p[j] == 'x' || p[j] == 'X'; n++; }
    HeapFree(GetProcessHeap(), 0, d); dater_semaine(); if (k != semaine.lundi) { memset(semaine.fait, 0, sizeof semaine.fait); ecrire_semaine(); }      /* nouvelle semaine : les cœurs se vident */
}
#define COLONNE(j) (137 + 26.6f * (j))
#define LIGNE(i) (69 + 43.f * (i))
static void dessin_semaine(Gadget *g) {
    static const unsigned C[] = { 0xff8fab, 0xffc46b, 0xb9a2ff }; static const wchar_t *const J[] = { L"L", L"M", L"M", L"J", L"V", L"S", L"D" }; wchar_t ch[MAX_PATH]; WIN32_FILE_ATTRIBUTE_DATA d; int i, j, a, k = lundi_courant(&a);
    chemin(ch, L"%ls\\semaine.txt", dossier); if (!semaine.nom[0][0] || k != semaine.lundi || (!exemple && GetFileAttributesExW(ch, GetFileExInfoStandard, &d) && CompareFileTime(&d.ftLastWriteTime, &date_semaine))) lire_semaine();
    encrer(BLANC, .96f); ecrire(L"Semaine", 26, 30, 100, 15, 600, GAUCHE);
    for (j = 0; j < 7; j++) { encrer(BLANC, j == a ? .98f : .45f); ecrire(J[j], COLONNE(j) - 12, 30, 24, 12.5f, j == a ? 700 : 500, CENTRE); }
    for (i = 0; i < 3; i++) {
        encrer(BLANC, .94f); ecrire(semaine.nom[i], 26, LIGNE(i), 98, 14, 500, GAUCHE);
        for (j = 0; j < 7; j++) { int s = g->survol && fabsf(g->sx - COLONNE(j)) < 13.3f && fabsf(g->sy - LIGNE(i)) < 21; if (semaine.fait[i][j]) encrer(C[i], 1); else encrer(BLANC, s ? .34f : .15f); trait(T_COEUR, COLONNE(j), LIGNE(i), s ? 21.5f : 19); }
    }
}
static int clic_semaine(Gadget *g, float x, float y) { int i, j; (void)g; for (i = 0; i < 3; i++) for (j = 0; j < 7; j++) if (fabsf(x - COLONNE(j)) < 13.3f && fabsf(y - LIGNE(i)) < 21) { semaine.fait[i][j] ^= 1; ecrire_semaine(); return 1; } return 0; }

/* ---------- la musique ---------- */
static struct { wchar_t titre[160], artiste[160]; const wchar_t *ligne; ID2D1Bitmap1 *pochette; int pl, ph, la, joue, vers; double pos, duree; ULONGLONG vu; Morceau m; } musique = { .vers = -1 };
static double position_musique(void) { double p = musique.pos + (musique.joue && !exemple ? (GetTickCount64() - musique.vu) / 1000. : 0); return musique.duree > 0 ? min(p, musique.duree) : p; }
static void recevoir_musique(void) {               /* le fil d'écoute a du nouveau */
    Morceau m; int neuf; if (!fil_musique) return; EnterCriticalSection(&cle_musique); m = recu; memset(&recu, 0, sizeof recu); neuf = recu_neuf; recu_neuf = 0; LeaveCriticalSection(&cle_musique); if (!neuf) { vider_morceau(&m); return; }
    copier(musique.titre, m.titre, 160); copier(musique.artiste, m.artiste[0] ? m.artiste : m.album, 160); musique.la = m.la; musique.joue = m.joue; musique.pos = m.pos; musique.duree = m.duree; musique.vu = m.vu;
    if (m.pl >= 0) { LIBERER(musique.pochette); if (m.pixels) { musique.pochette = bitmap(m.pixels, m.pl, m.ph); musique.pl = m.pl; musique.ph = m.ph; } }      /* -1 : la même pochette qu'avant */
    if (m.nb >= 0) { if (musique.m.texte) HeapFree(GetProcessHeap(), 0, musique.m.texte); if (musique.m.vers) HeapFree(GetProcessHeap(), 0, musique.m.vers); musique.m = m; musique.m.pixels = NULL; musique.ligne = NULL; musique.vers = -1; m.texte = NULL; m.vers = NULL; }
    vider_morceau(&m); cartes[MUSIQUE].sale = cartes[ENCOCHE].sale = 1; a_voir |= 1;
}
/* la ligne chantée en ce moment. Rend dans combien de secondes il faudra regarder de nouveau */
static double suivre_musique(void) {
    double p = position_musique(), d = 1; int i = -1, n = musique.m.nb; if (!musique.la || !musique.joue) return 60;
    if (n > 0) { while (i + 1 < n && musique.m.vers[i + 1].t <= p + .12) i++; d = i + 1 < n ? musique.m.vers[i + 1].t - p - .1 : 5; if (i != musique.vers) { musique.vers = i; musique.ligne = i >= 0 ? musique.m.vers[i].s : L""; cartes[MUSIQUE].sale = 1; a_voir |= 1; } d = min(d, 5); }
    cartes[MUSIQUE].sale = 1; a_voir |= 1; return max(.05, n > 0 ? d : 1 - fmod(p, 1) + .01);
}
static void exemple_musique(void) {
    wchar_t ch[MAX_PATH]; if (!exemple || musique.la) return;
    musique.la = musique.joue = 1; wcscpy(musique.titre, L"Néon lent"); wcscpy(musique.artiste, L"Atelier 204"); if (paroles) musique.ligne = L"la ville s’endort derrière la vitre"; musique.pos = 74; musique.duree = 221;
    chemin(ch, L"%ls\\scenes\\rouge\\fond.jpg", dossier); musique.pochette = petite_image(ch, 200, &musique.pl, &musique.ph);
}
static void dessin_musique(Gadget *g) {
    static const float X[] = { 112, 167, 222 }; double p; int i; wchar_t h[16], s[24]; exemple_musique(); p = position_musique();
    if (musique.pochette) vignette(musique.pochette, musique.pl, musique.ph, 19, 20, 74, 74, 15); else { encrer(BLANC, .09f); pastille(19, 20, 74, 74, 15); encrer(BLANC, .5f); trait(T_NOTE, 56, 57, 32); }
    encrer(BLANC, .97f); ecrire(musique.la ? musique.titre : L"Rien en lecture", 109, 45, 205, 16.5f, 600, GAUCHE); encrer(BLANC, .62f); ecrire(musique.la ? musique.artiste : L"Lance un morceau", 109, 68, 205, 13.5f, 400, GAUCHE);
    encrer(BLANC, .97f);
    if (!musique.la) ecrire_bloc(L"Ta musique s’affichera ici", 26, 116, 284, 68, 21.5f, 500, 32);
    else if (musique.ligne && musique.ligne[0]) ecrire_bloc(musique.ligne, 26, 116, 284, 68, 21.5f, 500, 32);
    else { _snwprintf(h, 15, L"%d:%02d", (int)p / 60, (int)p % 60); encrer(BLANC, .05f); points(h, 24.8f, 120.8f, 7.6f, 7.8f, 1); encrer(BLANC, .97f); p = points(h, 26, 122, 7.6f, 5.4f, 1); if (musique.duree > 0) { _snwprintf(s, 23, L"sur %d:%02d", (int)musique.duree / 60, (int)musique.duree % 60); encrer(BLANC, .62f); ecrire(s, 26 + (float)p + 14, 166, 120, 14, 400, GAUCHE); } p = position_musique(); }      /* pas de paroles : le temps écoulé */
    encrer(BLANC, .2f); pastille(26, 204, 282, 3.6f, 1.8f); if (musique.la && musique.duree > 0) { encrer(BLANC, .96f); pastille(26, 204, (float)max(3.6, 282 * min(1, p / musique.duree)), 3.6f, 1.8f); }
    for (i = 0; i < 3; i++) { if (g->survol && fabsf(g->sx - X[i]) < 24 && fabsf(g->sy - 232) < 20) { encrer(BLANC, .12f); rond(X[i], 232, 18); } encrer(BLANC, musique.la ? .97f : .4f); trait(i == 0 ? T_AVANT : i == 2 ? T_APRES : musique.joue ? T_PAUSE : T_LIRE, X[i], 232, 21); }
}
/* l'encoche : en haut de l'écran, seulement quand un morceau passe */
static void dessin_encoche(Gadget *g) {
    const float l = g->l, h = g->h, r = 12, o = 7; ID2D1PathGeometry *p = NULL; ID2D1GeometrySink *s = NULL; int i; static const float H[] = { 5, 11, 7, 13, 6 }; exemple_musique(); if (!musique.la) return;
    if (SUCCEEDED(ID2D1Factory_CreatePathGeometry((ID2D1Factory *)d2f, &p)) && SUCCEEDED(p->lpVtbl->Open(p, &s))) {
        D2D1_POINT_2F a = { 0, 0 }, b = { o, h - r }, c = { l - o - r, h }, d = { l - o, o }; D2D1_BEZIER_SEGMENT c1 = { { o * .6f, 0 }, { o, o * .4f }, { o, o } }, c2 = { { o, h - r * .45f }, { o + r * .45f, h }, { o + r, h } }, c3 = { { l - o - r * .45f, h }, { l - o, h - r * .45f }, { l - o, h - r } }, c4 = { { l - o, o * .4f }, { l - o * .6f, 0 }, { l, 0 } };
        ID2D1GeometrySink_BeginFigure(s, a, D2D1_FIGURE_BEGIN_FILLED); ID2D1GeometrySink_AddBezier(s, &c1); ID2D1GeometrySink_AddLine(s, b); ID2D1GeometrySink_AddBezier(s, &c2); ID2D1GeometrySink_AddLine(s, c); ID2D1GeometrySink_AddBezier(s, &c3); ID2D1GeometrySink_AddLine(s, d); ID2D1GeometrySink_AddBezier(s, &c4); ID2D1GeometrySink_EndFigure(s, D2D1_FIGURE_END_CLOSED); ID2D1GeometrySink_Close(s);
        encrer(0x050609, .97f); ID2D1RenderTarget_FillGeometry(CIBLE, (ID2D1Geometry *)p, (ID2D1Brush *)plume, NULL);
    }
    LIBERER(s); LIBERER(p);
    if (musique.pochette) vignette(musique.pochette, musique.pl, musique.ph, 17, 6, 19, 19, 5); else { encrer(BLANC, .7f); trait(T_NOTE, 26, 15.5f, 15); }
    encrer(BLANC, .95f); ecrire(musique.titre, 43, 15.5f, l - 86, 12.5f, 500, CENTRE);
    encrer(0xff8fab, 1); for (i = 0; i < 5; i++) pastille(l - 37 + i * 4.2f, 15.5f - (musique.joue ? H[i] : 2) / 2, 2.4f, musique.joue ? H[i] : 2, 1.2f);
}
static int clic_musique(Gadget *g, float x, float y) { if (g == &cartes[ENCOCHE]) { touches(VK_MEDIA_PLAY_PAUSE, 0); return 0; } if (y < 208) return 0; if (fabsf(x - 112) < 26) touches(VK_MEDIA_PREV_TRACK, 0); else if (fabsf(x - 167) < 26) touches(VK_MEDIA_PLAY_PAUSE, 0); else if (fabsf(x - 222) < 26) touches(VK_MEDIA_NEXT_TRACK, 0); return 0; }

/* ---------- les photos ---------- */
static struct { ID2D1Bitmap1 *b; int l, h; wchar_t cle[32]; } photos[2]; static int photos_lues;
static ID2D1Bitmap1 *petite_image(const wchar_t *ch, int cote, int *l, int *h) {      /* image ou vidéo, réduite ; Windows donne lui-même la vignette des vidéos */
    IShellItemImageFactory *f = NULL; HBITMAP b = NULL; SIZE t = { cote, cote }; BITMAP i; ID2D1Bitmap1 *r = NULL; unsigned char *p; int a, c;
    if (genre_de(wcsrchr(ch, L'\\') ? wcsrchr(ch, L'\\') + 1 : ch) != 1 && (p = pixels_fichier(ch, &a, &c))) { double e = (double)cote / min(a, c); IWICBitmap *s = NULL; IWICBitmapScaler *z = NULL; unsigned char *q; int nl = max(1, (int)(a * min(1, e))), nh = max(1, (int)(c * min(1, e)));
        if ((q = HeapAlloc(GetProcessHeap(), 0, (size_t)nl * nh * 4))) { if (SUCCEEDED(IWICImagingFactory_CreateBitmapFromMemory(wic, a, c, &GUID_WICPixelFormat32bppPBGRA, a * 4, a * c * 4, p, &s)) && SUCCEEDED(IWICImagingFactory_CreateBitmapScaler(wic, &z)) && SUCCEEDED(IWICBitmapScaler_Initialize(z, (IWICBitmapSource *)s, nl, nh, WICBitmapInterpolationModeFant)) && SUCCEEDED(IWICBitmapScaler_CopyPixels(z, NULL, nl * 4, nl * nh * 4, q))) { r = bitmap(q, nl, nh); *l = nl; *h = nh; } HeapFree(GetProcessHeap(), 0, q); }
        LIBERER(z); LIBERER(s); HeapFree(GetProcessHeap(), 0, p); if (r) return r; }
    if (SUCCEEDED(SHCreateItemFromParsingName(ch, NULL, &IID_IShellItemImageFactory, (void **)&f))) { if (FAILED(IShellItemImageFactory_GetImage(f, t, SIIGBF_BIGGERSIZEOK, &b))) b = NULL; LIBERER(f); }
    if (b && GetObjectW(b, sizeof i, &i) && i.bmWidth > 0 && abs(i.bmHeight) > 0) {
        BITMAPINFO e; HDC d = GetDC(NULL); a = i.bmWidth; c = abs(i.bmHeight); memset(&e, 0, sizeof e); e.bmiHeader.biSize = sizeof e.bmiHeader; e.bmiHeader.biWidth = a; e.bmiHeader.biHeight = -c; e.bmiHeader.biPlanes = 1; e.bmiHeader.biBitCount = 32;
        if ((p = HeapAlloc(GetProcessHeap(), 0, (size_t)a * c * 4))) { if (GetDIBits(d, b, 0, c, p, &e, DIB_RGB_COLORS) && finir_alpha(p, a * c)) { r = bitmap(p, a, c); *l = a; *h = c; } HeapFree(GetProcessHeap(), 0, p); } ReleaseDC(NULL, d);
    }
    if (b) DeleteObject(b);
    return r;
}
static void lire_photos(void) {                    /* les deux photos les plus récentes du dossier « photos » ; sans photo, deux autres fonds, et un clic les pose */
    wchar_t ch[MAX_PATH], n[2][MAX_PATH] = { L"", L"" }; WIN32_FIND_DATAW d; FILETIME t[2] = { { 0, 0 }, { 0, 0 } }; HANDLE h; int i, k = 0, cote = (int)(190 * lumieres[0].k);
    for (i = 0; i < 2; i++) { LIBERER(photos[i].b); photos[i].cle[0] = 0; } photos_lues = 1;
    chemin(ch, L"%ls\\photos\\*", dossier); h = FindFirstFileW(ch, &d);
    if (h != INVALID_HANDLE_VALUE) { do { if ((d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || genre_de(d.cFileName) != 3) continue; if (CompareFileTime(&d.ftLastWriteTime, &t[0]) > 0) { t[1] = t[0]; wcscpy(n[1], n[0]); t[0] = d.ftLastWriteTime; wcscpy(n[0], d.cFileName); } else if (CompareFileTime(&d.ftLastWriteTime, &t[1]) > 0) { t[1] = d.ftLastWriteTime; wcscpy(n[1], d.cFileName); } } while (FindNextFileW(h, &d)); FindClose(h); }
    for (i = 0; i < 2; i++) if (n[i][0]) { chemin(ch, L"%ls\\photos\\%ls", dossier, n[i]); if ((photos[k].b = petite_image(ch, cote, &photos[k].l, &photos[k].h))) k++; }
    for (i = nb_scenes - 1; i >= 0 && k < 2; i--) {
        Scene *s = &scenes[i]; int e, pris = 0; for (e = 0; e < nb_ecrans; e++) if (!wcscmp(ecrans[e].cle, s->cle)) pris = 1;
        if (pris) continue;
        if (s->genre) wcscpy(ch, s->fichier); else chemin(ch, L"%ls\\scenes\\%ls\\fond.jpg", dossier, s->cle);
        if ((photos[k].b = petite_image(ch, cote, &photos[k].l, &photos[k].h))) wcscpy(photos[k++].cle, s->cle);
    }
}
static void tourner(float cx, float cy, float deg) { float a = deg * .01745329f, c = cosf(a), s = sinf(a), k = base._11; D2D1_MATRIX_3X2_F m; m._11 = c * k; m._12 = s * k; m._21 = -s * k; m._22 = c * k; m._31 = base._31 + k * (cx - cx * c + cy * s); m._32 = base._32 + k * (cy - cx * s - cy * c); ID2D1RenderTarget_SetTransform(CIBLE, &m); }
static void photo(int i, float cx, float cy, float deg, int survol) {
    const float l = 142, h = 182; float x = cx - l / 2, y = cy - h / 2; int j; tourner(cx, cy, deg);
    for (j = 7; j > 0; j--) { encrer(0, .035f); pastille(x - j * 1.6f, y - j * 1.2f + 5, l + j * 3.2f, h + j * 3.2f, 4 + j * 1.6f); }
    encrer(survol ? 0xffffff : 0xf5f2ec, 1); pastille(x, y, l, h, 4); encrer(0x20242e, 1); pastille(x + 8, y + 8, l - 16, h - 40, 2); vignette(photos[i].b, photos[i].l, photos[i].h, x + 8, y + 8, l - 16, h - 40, 2); ID2D1RenderTarget_SetTransform(CIBLE, &base);
}
static void dessin_photos(Gadget *g) { int s = !g->survol ? -1 : g->sx < 128 ? 1 : 0; if (!photos_lues) lire_photos(); if (photos[1].b) photo(1, 96, 112, -6.5f, s == 1 && photos[1].cle[0]); if (photos[0].b) photo(0, 208, 158, 7, s == 0 && photos[0].cle[0]); }
static int clic_photos(Gadget *g, float x, float y) { int i = x < 128 ? 1 : 0; (void)g; (void)y; if (!photos[i].cle[0] || exemple) return 0; changer(ecran_g, photos[i].cle); wcscpy(choix[ecran_g], photos[i].cle); garder_reglages(); photos_lues = 0; peindre = 1; return 1; }

/* ---------- leur place, leur souris ---------- */
static void garder_gadgets(void) { wchar_t ch[MAX_PATH]; char t[1200]; int i, n; HANDLE h; DWORD e; if (exemple) return; n = sprintf(t, "# Gadgets : affiché (1) ou caché (0), puis sa place depuis la gauche (ou depuis la droite si le nombre est négatif), et depuis le haut.\r\n"); for (i = 0; i < NB_GADGETS; i++) n += sprintf(t + n, "%ls = %d %.0f %.0f\r\n", cartes[i].cle, cartes[i].montre, cartes[i].x, cartes[i].y); chemin(ch, L"%ls\\gadgets.txt", dossier); h = CreateFileW(ch, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL); if (h != INVALID_HANDLE_VALUE) { WriteFile(h, t, n, &e, NULL); CloseHandle(h); } }
static void remettre_gadgets(void) { int i; for (i = 0; i < NB_GADGETS; i++) { cartes[i].montre = 1; cartes[i].x = cartes[i].x0; cartes[i].y = cartes[i].y0; } }
static void lire_gadgets(void) {
    wchar_t ch[MAX_PATH]; char *d, *l; int i; remettre_gadgets(); if (exemple) return;
    chemin(ch, L"%ls\\gadgets.txt", dossier); if (!(d = lire(ch, NULL))) return;
    for (l = strtok(d, "\r\n"); l; l = strtok(NULL, "\r\n")) { char n[20]; int m; float x, y; if (sscanf(l, " %19[a-z] = %d %f %f", n, &m, &x, &y) != 4) continue; for (i = 0; i < NB_GADGETS; i++) { char c[20]; sprintf(c, "%ls", cartes[i].cle); if (!strcmp(c, n)) { cartes[i].montre = m != 0; cartes[i].x = x; cartes[i].y = y; } } }
    HeapFree(GetProcessHeap(), 0, d);
}
static void ranger_souris(Gadget *g) {              /* la fenêtre invisible suit sa carte */
    const Lumiere *u = &lumieres[ecran_g]; POINT o; if (!g->fen) return; o.x = ecran_gadgets()->r.left + (int)(gauche_de(g) * u->u); o.y = ecran_gadgets()->r.top + (int)(haut_de(g) * u->u); ScreenToClient(GetParent(g->fen), &o);
    SetWindowPos(g->fen, HWND_TOP, o.x, o.y, (int)(g->l * u->u), (int)(g->h * u->u), SWP_NOACTIVATE | (g->montre && !mode_icones ? SWP_SHOWWINDOW : SWP_HIDEWINDOW));
}
static void changer_mode(int icones_visibles) { int i; mode_icones = icones_visibles; icones_bureau(!sans_icones || mode_icones); for (i = 0; i < NB_GADGETS; i++) { cartes[i].sale = 1; ranger_souris(&cartes[i]); } a_voir |= 1; }
static void menu_gadget(int n) {
    HMENU m = CreatePopupMenu(), s = CreatePopupMenu(); POINT p; int r, i; wchar_t ch[MAX_PATH];
    for (i = 0; i < NB_GADGETS; i++) AppendMenuW(s, MF_STRING | (cartes[i].montre ? MF_CHECKED : 0), 100 + i, cartes[i].nom);
    if (n == SEMAINE) AppendMenuW(m, MF_STRING, 1, L"Changer les trois lignes");
    if (n == PHOTOS) AppendMenuW(m, MF_STRING, 2, L"Ouvrir le dossier des photos");
    AppendMenuW(m, MF_STRING, 3, L"Cacher ce gadget"); AppendMenuW(m, MF_POPUP, (UINT_PTR)s, L"Gadgets"); AppendMenuW(m, MF_STRING, 4, L"Tout remettre à sa place");
    GetCursorPos(&p); SetForegroundWindow(fen_base); r = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, fen_base, NULL); PostMessageW(fen_base, WM_NULL, 0, 0); DestroyMenu(m);
    if (r == 1) { chemin(ch, L"%ls\\semaine.txt", dossier); ShellExecuteW(NULL, L"open", L"notepad.exe", ch, NULL, SW_SHOWNORMAL); return; }
    if (r == 2) { chemin(ch, L"%ls\\photos", dossier); CreateDirectoryW(ch, NULL); ShellExecuteW(NULL, L"open", ch, NULL, NULL, SW_SHOWNORMAL); return; }
    if (!r) return;
    if (r == 3) cartes[n].montre = 0; else if (r == 4) remettre_gadgets(); else cartes[r - 100].montre ^= 1;
    garder_gadgets(); if (cartes[MUSIQUE].montre || cartes[ENCOCHE].montre) ouvrir_musique(); else fermer_musique();
    for (i = 0; i < NB_GADGETS; i++) { cartes[i].sale = 1; ranger_souris(&cartes[i]); } a_voir |= 1;
}
static void viser(Gadget *g, float x, float y) { g->survol = 1; g->sx = x; g->sy = y; if (g->clic && g->clic != clic_machine) { g->sale = 1; a_voir |= 1; } }
static LRESULT CALLBACK fen_gadget(HWND f, UINT m, WPARAM w, LPARAM l) {
    int i; Gadget *g = NULL; const Lumiere *u = &lumieres[ecran_g]; float x = (short)LOWORD(l) / max(.1f, u->u), y = (short)HIWORD(l) / max(.1f, u->u); POINT p; for (i = 0; i < NB_GADGETS; i++) if (cartes[i].fen == f) { g = &cartes[i]; break; }
    if (!g) return DefWindowProcW(f, m, w, l);
    switch (m) {
    case WM_MOUSEMOVE:
        if (gadget_pris == i) {
            GetCursorPos(&p); if (!a_bouge && abs(p.x - depart.x) + abs(p.y - depart.y) < 8) return 0;
            a_bouge = 1; x = pris_x + (p.x - depart.x) / u->u; y = pris_y + (p.y - depart.y) / u->u; x = floorf(x / 8 + .5f) * 8; y = floorf(y / 8 + .5f) * 8; x = max(0, min(x, u->l - g->l)); g->y = max(0, min(y, u->h - g->h)); g->x = x + g->l / 2 > u->l / 2 ? min(-1, x + g->l - u->l) : x; ranger_souris(g); a_voir |= 1; return 0;
        }
        if (!g->survol) { TRACKMOUSEEVENT e = { sizeof e, TME_LEAVE, f, 0 }; TrackMouseEvent(&e); } viser(g, x, y); return 0;
    case WM_MOUSELEAVE: g->survol = 0; g->sale = 1; a_voir |= 1; return 0;
    case WM_LBUTTONDOWN: gadget_pris = i; a_bouge = 0; GetCursorPos(&depart); pris_x = gauche_de(g); pris_y = haut_de(g); SetCapture(f); return 0;
    case WM_LBUTTONUP: if (gadget_pris != i) return 0; gadget_pris = -1; ReleaseCapture(); if (a_bouge) garder_gadgets(); else if (g->clic && g->clic(g, x, y)) { g->sale = 1; a_voir |= 1; } return 0;
    case WM_CAPTURECHANGED: gadget_pris = -1; return 0;
    case WM_RBUTTONUP: menu_gadget(i); return 0;
    case WM_ERASEBKGND: return 1;
    }
    return DefWindowProcW(f, m, w, l);
}

/* ---------- ouvrir, tenir à jour, fermer ---------- */
static void fermer_gadgets(void) { int i; fermer_musique(); for (i = 0; i < NB_GADGETS; i++) { HWND f = cartes[i].fen; cartes[i].fen = NULL; if (f && IsWindow(f)) DestroyWindow(f); fermer_feuille(&cartes[i].f); } for (i = 0; i < 2; i++) LIBERER(photos[i].b); photos_lues = 0; LIBERER(img_lune); LIBERER(musique.pochette); gadgets_ouverts = 0; gadget_pris = -1; }
static void ouvrir_gadgets(void) {
    static int pret; int i; HINSTANCE in = GetModuleHandleW(NULL);
    if (!gadgets || !app || !ouvrir_verre() || !ouvrir_encre()) return;
    ecran_g = mode_fenetre || gadgets > nb_ecrans ? 0 : gadgets - 1;      /* écran débranché : ils reviennent sur le principal */
    if (!pret) { WNDCLASSW c; pret = 1; memset(&c, 0, sizeof c); c.lpfnWndProc = fen_gadget; c.hInstance = in; c.lpszClassName = L"CYBEROS Gadget"; c.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW); c.hbrBackground = GetStockObject(BLACK_BRUSH); RegisterClassW(&c); }
    lire_gadgets(); lire_machine();
    for (i = 0; i < NB_GADGETS; i++) {
        Gadget *g = &cartes[i]; g->sale = 1; g->der = 0; g->survol = 0; if (mode_fenetre) continue;
        /* presque invisible, sur la même couche que les icônes du bureau, et juste au-dessus d'elles : « afficher le bureau » la laisse en place */
        g->fen = CreateWindowExW(WS_EX_LAYERED | WS_EX_NOPARENTNOTIFY, L"CYBEROS Gadget", g->nom, WS_CHILD, 0, 0, 8, 8, GetParent(fen_hote), NULL, in, NULL); if (!g->fen) { journal(L"Gadget « %ls » sans souris (%lu)", g->nom, GetLastError()); continue; }
        SetLayeredWindowAttributes(g->fen, 0, 1, LWA_ALPHA); ranger_souris(g);
    }
    gadgets_ouverts = 1; peindre = 1; if (cartes[MUSIQUE].montre || cartes[ENCOCHE].montre) ouvrir_musique();
    journal(L"Gadgets en place");
}
static double gadgets_tour(double t) {
    static int minute_vue = -1; double apres = t + 60; int i; SYSTEMTIME s; if (!gadgets_ouverts || mode_icones) return apres;
    GetLocalTime(&s); i = s.wHour * 60 + s.wMinute; if (i != minute_vue) { minute_vue = i; for (i = 0; i < NB_GADGETS; i++) if (!cartes[i].rythme && cartes[i].montre) cartes[i].sale = 1; a_voir |= 1; }
    apres = t + 60.05 - s.wSecond - s.wMilliseconds / 1000.;
    if (cartes[PROCESSEUR].montre || cartes[CARTE].montre || cartes[MEMOIRE].montre) { static double der; if (t - der >= 2 || t < der) { int c = machine.cpu, g = machine.gpu, r = machine.ram; der = t; lire_machine(); if (c != machine.cpu) cartes[PROCESSEUR].sale = 1; if (r != machine.ram) cartes[MEMOIRE].sale = 1; if (g != machine.gpu || machine.gpu >= 0) cartes[CARTE].sale = 1; a_voir |= 1; } apres = min(apres, der + 2); }
    if (cartes[MUSIQUE].montre && !exemple) { static double quand; if (t >= quand || quand > t + 61 || cartes[MUSIQUE].sale) quand = t + suivre_musique(); apres = min(apres, quand); }
    return apres;
}
static void peindre_gadgets(const Ecran *e) {
    const Lumiere *u = &lumieres[ecran_g]; int i; if (!gadgets_ouverts || !u->pret || mode_icones) return;
    for (i = 0; i < NB_GADGETS; i++) {
        Gadget *g = &cartes[i]; float ox, oy; Plaque p = { g->l, g->h, 25, 1, .3f, .34f, .66f, .15f, 1 }; if (!g->montre) continue;
        if (g->sale && ouvrir_feuille(&g->f, (int)ceilf(g->l * u->k), (int)ceilf(g->h * u->k))) { g->sale = 0; debuter(&g->f, u->k, 0, 0); g->dessin(g); finir(); }
        ox = floorf(gauche_de(g) * u->k + .5f); oy = floorf(haut_de(g) * u->k + .5f); if (g->plaque) poser_plaque(u, &p, e->cible, u->k, ox, oy, ox / u->k, oy / u->k); poser_feuille(&g->f, e->cible, ox, oy, 1);
    }
}

/* ---------- ce que le moteur appelle ---------- */
static void fermer_interface(void) { if (sans_icones && !mode_fenetre && (nb_barres || gadgets_ouverts)) icones_bureau(1); fermer_barres(); fermer_gadgets(); fermer_lumieres(); mode_icones = 0; }
static void fermer_gpu_interface(void) { fermer_gpu_barre(); fermer_encre(); fermer_verre(); }
static void ouvrir_interface(void) { int i; if (!barre && !gadgets) return; for (i = 0; i < nb_ecrans; i++) mesurer_ecran(&ecrans[i]); ouvrir_barres(); ouvrir_gadgets(); if (!mode_fenetre && sans_icones && gadgets_ouverts) { poster_garde(); icones_bureau(0); } }
static double interface_tour(double t, int dort) { double a = barres_tour(t), b = dort ? t + 60 : gadgets_tour(t); return min(a, b); }
static void peindre_interface(Ecran *e, double t, int force) {
    int i = (int)(e - ecrans), g = gadgets_ouverts && i == ecran_g; if (!g && i >= nb_barres) return;
    if (eclairer(e, t, force) && i < nb_barres) barres[i].lumiere = 1;
    if (g) peindre_gadgets(e);
    if (mode_fenetre && i < nb_barres) peindre_barre(&barres[i], e->cible, (float)(barres[i].r.left - barres[i].m.left), (float)(barres[i].r.top - barres[i].m.top), 0);
}
