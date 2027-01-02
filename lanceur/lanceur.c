// cyberos_lanceur.exe : la recherche de CyberOS. Une touche, quelques lettres, Entrée : l'appli s'ouvre.
// Il remplace le panneau de recherche de Windows, qui garde en permanence sept programmes ouverts. Lui ne tourne que pendant qu'on s'en sert.
//   cyberos_lanceur.exe                     ouvre la fenêtre (le mode jeu l'appelle avec Alt + Espace)
//   cyberos_lanceur.exe --texte "mot"       l'ouvre avec ce texte déjà tapé
//   cyberos_lanceur.exe --liste "mot" f.txt écrit ce qu'il trouve dans un fichier, sans rien afficher (pour les essais)
// Il cherche les applis, les réglages de Windows, calcule (12*7), et peut passer la main à l'Explorateur ou au navigateur. Rien n'est envoyé tant que tu ne choisis pas « sur le web ».
// Compiler : x86_64-w64-mingw32-gcc -std=c11 -O2 -s -municode -mwindows -o cyberos_lanceur.exe lanceur.c -lole32 -luuid -lshell32 -lshlwapi -lgdi32 -lmsimg32 -ldwmapi -lpowrprof
#define _WIN32_WINNT 0x0A00
#define COBJMACROS
#include <windows.h>
#include <windowsx.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shlguid.h>
#include <shlwapi.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <powrprof.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <wchar.h>

#define VUES 8
enum { APPLI, REGLAGE, ACTION, CALCUL, FICHIERS, WEB };
typedef struct { wchar_t nom[128], id[400], cle[128]; int sorte, fois, note, icFait; HBITMAP ic; int icL; } CHOSE;
static CHOSE *tout; static int nTout, place; static CHOSE extra[3]; static CHOSE *vus[VUES + 1]; static int nVus, sel, confirme;
static wchar_t q[128], dossier[MAX_PATH], moteur[200] = L"https://www.google.com/search?q=%ls"; static HWND fen; static int dpi = 96; static HFONT grand, normal, petit; static CRITICAL_SECTION verrou; static double t0;
static double maintenant(void) { static LARGE_INTEGER f; LARGE_INTEGER t; if (!f.QuadPart) QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return (double)t.QuadPart / f.QuadPart; }
#define P(x) MulDiv(x, dpi, 96)

// Minuscules sans accents : « reglages » trouve « Réglages »
static void cle(const wchar_t *s, wchar_t *d, int n) {
  wchar_t a[256], b[256]; int k = LCMapStringEx(LOCALE_NAME_INVARIANT, LCMAP_LOWERCASE, s, -1, a, 256, NULL, NULL, 0); if (!k) { *d = 0; return; } k = FoldStringW(MAP_COMPOSITE, a, -1, b, 256); if (!k) wcscpy(b, a);
  int j = 0; for (int i = 0; b[i] && j < n - 1; i++) if (b[i] < 0x300 || b[i] > 0x36F) d[j++] = b[i]; d[j] = 0;
}
static CHOSE *ajouter(const wchar_t *nom, const wchar_t *id, int sorte, int fois) {
  if (nTout == place) { place = place ? place * 2 : 256; tout = realloc(tout, place * sizeof *tout); } CHOSE *c = &tout[nTout++]; memset(c, 0, sizeof *c); wcsncpy(c->nom, nom, 127); wcsncpy(c->id, id, 399); cle(nom, c->cle, 128); c->sorte = sorte; c->fois = fois; return c;
}
// Nom affiché, adresse, et mots qui le font trouver aussi
static const wchar_t *FIXES[][3] = {
  { L"Réglages", L"ms-settings:", L"parametres options" },
  { L"Affichage", L"ms-settings:display", L"ecran resolution hdr frequence hz moniteur" },
  { L"Son", L"ms-settings:sound", L"audio volume micro casque" },
  { L"Bluetooth et appareils", L"ms-settings:bluetooth", L"manette souris clavier" },
  { L"Réseau et internet", L"ms-settings:network", L"wifi ethernet vpn" },
  { L"Wi-Fi", L"ms-settings:network-wifi", L"wifi reseau" },
  { L"Windows Update", L"ms-settings:windowsupdate", L"mises a jour maj" },
  { L"Désinstaller une appli", L"ms-settings:appsfeatures", L"supprimer enlever programmes applications" },
  { L"Applis au démarrage", L"ms-settings:startupapps", L"lancement demarrer" },
  { L"Applis par défaut", L"ms-settings:defaultapps", L"navigateur ouvrir avec" },
  { L"Stockage", L"ms-settings:storagesense", L"disque place nettoyer" },
  { L"Alimentation et veille", L"ms-settings:powersleep", L"energie batterie" },
  { L"Carte graphique", L"ms-settings:display-advancedgraphics", L"gpu hags vrr" },
  { L"Mode Jeu de Windows", L"ms-settings:gaming-gamemode", L"game mode" },
  { L"Sécurité Windows", L"windowsdefender:", L"defender antivirus virus" },
  { L"Personnalisation", L"ms-settings:personalization", L"theme fond ecran couleurs" },
  { L"Souris", L"ms-settings:mousetouchpad", L"sensibilite" },
  { L"Clavier et saisie", L"ms-settings:typing", L"langue" },
  { L"Date et heure", L"ms-settings:dateandtime", L"horloge fuseau" },
  { L"Confidentialité", L"ms-settings:privacy", L"camera micro localisation" },
  { L"Notifications", L"ms-settings:notifications", L"ne pas deranger" },
  { L"À propos de ce PC", L"ms-settings:about", L"version nom processeur memoire ram" },
  { L"Gestionnaire des tâches", L"taskmgr.exe", L"processus fermer" },
  { L"Gestionnaire de périphériques", L"devmgmt.msc", L"pilotes drivers" },
  { L"Panneau de configuration", L"control.exe", L"" } };
static const wchar_t *ACTIONS[][2] = { { L"Verrouiller", L"verrouiller" }, { L"Mettre en veille", L"veille" }, { L"Redémarrer", L"redemarrer" }, { L"Éteindre", L"eteindre" } };

// Les applis sont gardées dans un petit fichier : la fenêtre s'ouvre sans attendre, puis la vraie liste est relue derrière
static void lireListe(void) {
  wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\applis.txt", dossier); FILE *f = _wfopen(p, L"r, ccs=UTF-8"); if (!f) return; static wchar_t l[700];
  while (fgetws(l, 700, f)) { l[wcscspn(l, L"\r\n")] = 0; wchar_t *a = wcschr(l, L'\t'), *b = a ? wcschr(a + 1, L'\t') : NULL; if (!wcsncmp(l, L"web\t", 4)) { if (wcsstr(l + 4, L"%ls") && wcslen(l + 4) < 199) wcscpy(moteur, l + 4); continue; } if (!b) continue; *a = *b = 0; ajouter(b + 1, a + 1, APPLI, _wtoi(l)); }
  fclose(f);
}
static void ecrireListe(void) {
  wchar_t p[MAX_PATH], t[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\applis.txt", dossier); swprintf(t, MAX_PATH, L"%ls\\applis.nouveau", dossier); FILE *f = _wfopen(t, L"w, ccs=UTF-8"); if (!f) return; fwprintf(f, L"web\t%ls\n", moteur);
  for (int i = 0; i < nTout; i++) if (tout[i].sorte == APPLI) fwprintf(f, L"%d\t%ls\t%ls\n", tout[i].fois, tout[i].id, tout[i].nom);
  fclose(f); MoveFileExW(t, p, MOVEFILE_REPLACE_EXISTING);
}
static int lireApplis(void) {
  // Le même dossier que la liste du menu Démarrer : programmes classiques et applis du Store ensemble
  IShellItem *d = NULL; IEnumShellItems *e = NULL; IShellItem *x; if (FAILED(SHGetKnownFolderItem(&FOLDERID_AppsFolder, KF_FLAG_DEFAULT, NULL, &IID_IShellItem, (void **)&d))) return 0;
  CHOSE *neuf = NULL; int n = 0, pl = 0; if (SUCCEEDED(IShellItem_BindToHandler(d, NULL, &BHID_EnumItems, &IID_IEnumShellItems, (void **)&e)) && e) {
    while (IEnumShellItems_Next(e, 1, &x, NULL) == S_OK) { wchar_t *nom = NULL, *id = NULL; IShellItem_GetDisplayName(x, SIGDN_NORMALDISPLAY, &nom); IShellItem_GetDisplayName(x, SIGDN_PARENTRELATIVEPARSING, &id);
      if (nom && id && wcslen(id) < 399 && !StrStrIW(nom, L"désinstaller") && !StrStrIW(nom, L"uninstall")) { if (n == pl) { pl = pl ? pl * 2 : 256; neuf = realloc(neuf, pl * sizeof *neuf); } CHOSE *c = &neuf[n++]; memset(c, 0, sizeof *c); wcsncpy(c->nom, nom, 127); wcscpy(c->id, id); }
      CoTaskMemFree(nom); CoTaskMemFree(id); IShellItem_Release(x); } IEnumShellItems_Release(e); }
  IShellItem_Release(d); if (!n) return 0;
  EnterCriticalSection(&verrou); CHOSE *vieux = tout; int nv = nTout; tout = NULL; nTout = place = 0;
  for (int i = 0; i < n; i++) { int fois = 0; for (int j = 0; j < nv; j++) if (vieux[j].sorte == APPLI && !wcscmp(vieux[j].id, neuf[i].id)) { fois = vieux[j].fois; break; } ajouter(neuf[i].nom, neuf[i].id, APPLI, fois); }
  for (int j = 0; j < nv; j++) if (vieux[j].sorte != APPLI) wcscpy(ajouter(vieux[j].nom, vieux[j].id, vieux[j].sorte, 0)->cle, vieux[j].cle);   // garde ses mots cachés (« maj » pour Windows Update)
  nVus = 0; for (int j = 0; j < nv; j++) if (vieux[j].ic) DeleteObject(vieux[j].ic); free(vieux); free(neuf); ecrireListe(); LeaveCriticalSection(&verrou); return n;
}

// Petite calculette : + - * / ^ ( ), virgule ou point
static const wchar_t *c_; static int c_ok; static double somme(void);
static void blanc(void) { while (*c_ == L' ') c_++; }
static double atome(void) { blanc(); if (*c_ == L'-') { c_++; return -atome(); } if (*c_ == L'(') { c_++; double x = somme(); blanc(); if (*c_ == L')') c_++; else c_ok = 0; return x; }
  double x = 0, u = 1; int n = 0, v = 0; for (; iswdigit(*c_) || *c_ == L',' || *c_ == L'.'; c_++) { if (iswdigit(*c_)) { n++; if (v) x += (*c_ - L'0') * (u /= 10); else x = x * 10 + (*c_ - L'0'); } else if (v++) c_ok = 0; } if (!n) c_ok = 0; return x; }
static double puiss(void) { double x = atome(); blanc(); if (*c_ == L'^') { c_++; return pow(x, puiss()); } return x; }
static double produit(void) { double x = puiss(); for (;;) { blanc(); if (*c_ == L'*' || *c_ == L'x' || *c_ == 0xD7) { c_++; x *= puiss(); } else if (*c_ == L'/' || *c_ == 0xF7) { c_++; x /= puiss(); } else return x; } }
static double somme(void) { double x = produit(); for (;;) { blanc(); if (*c_ == L'+') { c_++; x += produit(); } else if (*c_ == L'-') { c_++; x -= produit(); } else return x; } }
static int calculer(const wchar_t *s, double *r) { if (!wcspbrk(s, L"+-*/^x\u00D7\u00F7") || !(iswdigit(*s) || *s == L'(' || *s == L'-')) return 0; c_ = s; c_ok = 1; *r = somme(); blanc(); return c_ok && !*c_ && isfinite(*r); }

static int noter(const CHOSE *c, const wchar_t *k) {
  int n = (int)wcslen(k), m = 0; if (!n) return c->sorte == APPLI ? 1 + min(c->fois, 50) : 0; const wchar_t *p = wcsstr(c->cle, k);
  if (p == c->cle) m = 100; else { for (const wchar_t *x = p; x; x = wcsstr(x + 1, k)) if (x[-1] == L' ' || x[-1] == L'-' || x[-1] == L'(' || x[-1] == L'\'') { int mots = 0; for (const wchar_t *y = c->cle; y < x; y++) mots += *y == L' '; m = 80 - min(mots, 9); break; }   // plus le mot est près du début, mieux c'est
    if (!m) { int i = 0; wchar_t av = L' '; for (const wchar_t *x = c->cle; *x && i < n; av = *x++) if ((av == L' ' || av == L'-') && *x == k[i]) i++; if (i == n && n > 1) m = 70; else if (p) m = 50; } }
  return m ? m + min(c->fois, 30) * 2 - (c->sorte != APPLI ? 5 : 0) : 0;
}
static int parNote(const void *a, const void *b) { const CHOSE *x = *(CHOSE *const *)a, *y = *(CHOSE *const *)b; if (x->note != y->note) return y->note - x->note; int l = (int)wcslen(x->cle) - (int)wcslen(y->cle); return *q && l ? l : wcscmp(x->cle, y->cle); }
static void chercher(void) {
  wchar_t k[128]; cle(q, k, 128); static CHOSE **l; static int pl; if (pl < nTout) l = realloc(l, (pl = nTout + 64) * sizeof *l); int n = 0;
  for (int i = 0; i < nTout; i++) if ((tout[i].note = noter(&tout[i], k))) l[n++] = &tout[i];
  qsort(l, n, sizeof *l, parNote); nVus = 0; double r; int e = 0;
  if (calculer(k, &r)) { CHOSE *c = &extra[e++]; memset(c, 0, sizeof *c); c->sorte = CALCUL; swprintf(c->id, 100, L"%.12g", r); for (wchar_t *x = c->id; *x; x++) if (*x == L'.') *x = L','; swprintf(c->nom, 128, L"= %ls", c->id); vus[nVus++] = c; }
  for (int i = 0; i < n && nVus < (*q ? VUES - 2 : VUES); i++) vus[nVus++] = l[i];
  if (*q && !e) for (int i = 0; i < 2; i++) { CHOSE *c = &extra[1 + i]; memset(c, 0, sizeof *c); c->sorte = i ? WEB : FICHIERS; swprintf(c->nom, 128, i ? L"Chercher « %.60ls » sur le web" : L"Chercher « %.60ls » dans mes fichiers", q); vus[nVus++] = c; }
  sel = 0; confirme = 0;
}

static void echapper(const wchar_t *s, wchar_t *d, int n) { char u[512]; WideCharToMultiByte(CP_UTF8, 0, s, -1, u, sizeof u, NULL, NULL); int j = 0; for (unsigned char *p = (unsigned char *)u; *p && j < n - 4; p++) if (isalnum(*p)) d[j++] = *p; else j += swprintf(d + j, n - j, L"%%%02X", *p); d[j] = 0; }
static int ouvrir(CHOSE *c, int admin) {   // 1 : on ferme la fenêtre
  wchar_t x[1400], m[600]; if (c->sorte == ACTION && wcscmp(c->id, L"verrouiller") && !confirme) { confirme = 1; return 0; }
  ShowWindow(fen, SW_HIDE);
  if (c->sorte == APPLI) { swprintf(x, 1400, L"shell:AppsFolder\\%ls", c->id); ShellExecuteW(NULL, admin ? L"runas" : NULL, x, NULL, NULL, SW_SHOWNORMAL); c->fois++; ecrireListe(); }
  else if (c->sorte == REGLAGE) ShellExecuteW(NULL, NULL, c->id, NULL, NULL, SW_SHOWNORMAL);
  else if (c->sorte == CALCUL) { size_t o = (wcslen(c->id) + 1) * 2; HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, o); if (g && OpenClipboard(fen)) { memcpy(GlobalLock(g), c->id, o); GlobalUnlock(g); EmptyClipboard(); SetClipboardData(CF_UNICODETEXT, g); CloseClipboard(); } }
  else if (c->sorte == FICHIERS) { wchar_t ou[300], *p = NULL; SHGetKnownFolderPath(&FOLDERID_Profile, 0, NULL, &p); echapper(p ? p : L"C:\\", ou, 300); CoTaskMemFree(p); echapper(q, m, 600); swprintf(x, 1400, L"search-ms:query=%ls&crumb=location:%ls", m, ou); ShellExecuteW(NULL, NULL, x, NULL, NULL, SW_SHOWNORMAL); }
  else if (c->sorte == WEB) { echapper(q, m, 600); swprintf(x, 1400, moteur, m); ShellExecuteW(NULL, NULL, x, NULL, NULL, SW_SHOWNORMAL); }
  else if (!wcscmp(c->id, L"verrouiller")) LockWorkStation(); else if (!wcscmp(c->id, L"veille")) SetSuspendState(FALSE, FALSE, FALSE);
  else { GetSystemDirectoryW(m, 500); wcscat(m, L"\\shutdown.exe"); ShellExecuteW(NULL, NULL, m, !wcscmp(c->id, L"eteindre") ? L"/s /t 0" : L"/r /t 0", NULL, SW_HIDE); }
  return 1;
}

// --- la fenêtre : dessinée à la main, sans bibliothèque
#define FOND RGB(20, 17, 30)
#define CHOISI RGB(48, 38, 84)
#define TEXTE RGB(238, 236, 246)
#define DOUX RGB(160, 154, 184)
#define ACCENT RGB(150, 112, 255)
static int H(void) { return P(64) + (nVus ? P(8) + nVus * P(46) + P(8) : 0); }
static void icone(HDC d, CHOSE *c, int x, int y, int t) {
  if (!c->icFait) { c->icFait = 1; wchar_t p[440] = L""; if (c->sorte == APPLI) swprintf(p, 440, L"shell:AppsFolder\\%ls", c->id); else if (c->sorte == REGLAGE || c->sorte == ACTION) wcscpy(p, L"shell:AppsFolder\\windows.immersivecontrolpanel_cw5n1h2txyewy!microsoft.windows.immersivecontrolpanel");
    IShellItemImageFactory *f = NULL; SIZE s = { t, t }; if (*p && SUCCEEDED(SHCreateItemFromParsingName(p, NULL, &IID_IShellItemImageFactory, (void **)&f))) { if (FAILED(IShellItemImageFactory_GetImage(f, s, SIIGBF_ICONONLY, &c->ic))) c->ic = NULL; IShellItemImageFactory_Release(f); } BITMAP b; if (c->ic && GetObjectW(c->ic, sizeof b, &b)) c->icL = b.bmWidth; }
  if (c->ic) { HDC m = CreateCompatibleDC(d); HGDIOBJ v = SelectObject(m, c->ic); BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA }; AlphaBlend(d, x, y, t, t, m, 0, 0, c->icL, c->icL, bf); SelectObject(m, v); DeleteDC(m); }
  else { const wchar_t *s = c->sorte == CALCUL ? L"=" : c->sorte == WEB ? L"@" : L"?"; RECT r = { x, y, x + t, y + t }; SelectObject(d, normal); SetTextColor(d, ACCENT); DrawTextW(d, s, 1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE); }
}
static void peindre(HDC e, int l, int h) {
  HDC d = CreateCompatibleDC(e); HBITMAP b = CreateCompatibleBitmap(e, l, h); HGDIOBJ v = SelectObject(d, b); RECT r = { 0, 0, l, h }; HBRUSH f = CreateSolidBrush(FOND); FillRect(d, &r, f); DeleteObject(f); SetBkMode(d, TRANSPARENT);
  RECT s = { P(24) + (*q ? 0 : P(8)), 0, l - P(24), P(64) }; SelectObject(d, grand); SetTextColor(d, *q ? TEXTE : DOUX); DrawTextW(d, *q ? q : L"Chercher une appli, un réglage, calculer…", -1, &s, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | (*q ? 0 : DT_END_ELLIPSIS));
  SIZE z = { 0, 0 }; if (*q) GetTextExtentPoint32W(d, q, (int)wcslen(q), &z); RECT c = { P(25) + z.cx, P(20), P(27) + z.cx, P(44) }; f = CreateSolidBrush(ACCENT); FillRect(d, &c, f); DeleteObject(f);
  EnterCriticalSection(&verrou); if (nVus) { RECT t = { 0, P(64), l, P(64) + 1 }; f = CreateSolidBrush(CHOISI); FillRect(d, &t, f); DeleteObject(f); }
  for (int i = 0; i < nVus; i++) { int y = P(72) + i * P(46); if (i == sel) { HBRUSH k = CreateSolidBrush(CHOISI); HGDIOBJ kb = SelectObject(d, k), kp = SelectObject(d, GetStockObject(NULL_PEN)); RoundRect(d, P(8), y, l - P(8), y + P(46), P(14), P(14)); SelectObject(d, kb); SelectObject(d, kp); DeleteObject(k); }
    icone(d, vus[i], P(22), y + P(9), P(28)); RECT t = { P(64), y, l - P(130), y + P(46) }; SelectObject(d, normal); SetTextColor(d, TEXTE); DrawTextW(d, confirme && i == sel ? L"Entrée encore une fois pour confirmer" : vus[i]->nom, -1, &t, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
    static const wchar_t *S[] = { L"Appli", L"Réglage", L"PC", L"Copier", L"Explorateur", L"Navigateur" }; RECT g = { l - P(126), y, l - P(24), y + P(46) }; SelectObject(d, petit); SetTextColor(d, DOUX); DrawTextW(d, S[vus[i]->sorte], -1, &g, DT_SINGLELINE | DT_VCENTER | DT_RIGHT); }
  LeaveCriticalSection(&verrou); BitBlt(e, 0, 0, l, h, d, 0, 0, SRCCOPY); SelectObject(d, v); DeleteObject(b); DeleteDC(d);
}
static void ajuster(void) { EnterCriticalSection(&verrou); chercher(); int h = H(); LeaveCriticalSection(&verrou); SetWindowPos(fen, NULL, 0, 0, P(640), h, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); InvalidateRect(fen, NULL, FALSE); }
static DWORD WINAPI relire(void *p) { (void)p; CoInitializeEx(NULL, COINIT_APARTMENTTHREADED); if (lireApplis()) PostMessageW(fen, WM_APP, 0, 0); CoUninitialize(); return 0; }
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
  switch (m) {
    case WM_PAINT: { PAINTSTRUCT p; HDC d = BeginPaint(w, &p); RECT r; GetClientRect(w, &r); peindre(d, r.right, r.bottom); EndPaint(w, &p); return 0; }
    case WM_ERASEBKGND: return 1;
    case WM_APP: { int g = sel; ajuster(); if (g < nVus) sel = g; return 0; }
    case WM_CHAR: { int n = (int)wcslen(q); if (a == 8) { if (n) q[n - 1] = 0; } else if (a == 0x7F) { while (n && q[n - 1] == L' ') q[--n] = 0; while (n && q[n - 1] != L' ') q[--n] = 0; } else if (a == 1) *q = 0;
      else if (a == 22) { if (OpenClipboard(w)) { HANDLE h = GetClipboardData(CF_UNICODETEXT); const wchar_t *s = h ? GlobalLock(h) : NULL; for (; s && *s && n < 126; s++) if (*s >= 32) q[n++] = *s; q[n] = 0; if (h) GlobalUnlock(h); CloseClipboard(); } } else if (a >= 32 && n < 126) { q[n] = (wchar_t)a; q[n + 1] = 0; } else return 0; ajuster(); return 0; }
    case WM_KEYDOWN: if (a == VK_ESCAPE) { DestroyWindow(w); return 0; } if ((a == VK_DOWN || a == VK_UP || a == VK_TAB) && nVus) { int s = a == VK_UP || (a == VK_TAB && GetKeyState(VK_SHIFT) < 0) ? -1 : 1; sel = (sel + s + nVus) % nVus; confirme = 0; InvalidateRect(w, NULL, FALSE); return 0; }
      if (a == VK_RETURN && nVus) { if (ouvrir(vus[sel], GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_SHIFT) < 0)) DestroyWindow(w); else InvalidateRect(w, NULL, FALSE); } return 0;
    case WM_MOUSEMOVE: { static LPARAM der = -1; if (b == der) return 0; if (der != -1) { int i = (GET_Y_LPARAM(b) - P(72)) / P(46); if (GET_Y_LPARAM(b) >= P(72) && i < nVus && i != sel) { sel = i; confirme = 0; InvalidateRect(w, NULL, FALSE); } } der = b; return 0; }
    case WM_LBUTTONUP: { int i = (GET_Y_LPARAM(b) - P(72)) / P(46); if (GET_Y_LPARAM(b) >= P(72) && i < nVus) { sel = i; if (ouvrir(vus[i], 0)) DestroyWindow(w); else InvalidateRect(w, NULL, FALSE); } return 0; }
    case WM_ACTIVATE: if (LOWORD(a) == WA_INACTIVE && IsWindowVisible(w)) DestroyWindow(w); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
  }
  return DefWindowProcW(w, m, a, b);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE av, PWSTR ligne, int vue) {
  (void)av; (void)ligne; (void)vue; t0 = maintenant(); InitializeCriticalSection(&verrou); CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
  if (!GetEnvironmentVariableW(L"CYBEROS_DOSSIER", dossier, MAX_PATH)) { wchar_t *l = NULL; SHGetKnownFolderPath(&FOLDERID_LocalAppData, 0, NULL, &l); swprintf(dossier, MAX_PATH, L"%ls\\CyberOS", l ? l : L"."); CoTaskMemFree(l); } CreateDirectoryW(dossier, NULL);
  lireListe(); for (size_t i = 0; i < ARRAYSIZE(FIXES); i++) { CHOSE *c = ajouter(FIXES[i][0], FIXES[i][1], REGLAGE, 0); wcsncat(c->cle, L" ", 1); wcsncat(c->cle, FIXES[i][2], 127 - wcslen(c->cle)); } for (size_t i = 0; i < ARRAYSIZE(ACTIONS); i++) ajouter(ACTIONS[i][0], ACTIONS[i][1], ACTION, 0);
  if (__argc > 3 && !wcscmp(__wargv[1], L"--liste")) { double a = maintenant(); int n = lireApplis(); double b = maintenant(); FILE *f = _wfopen(__wargv[3], L"a, ccs=UTF-8"); if (!f) return 1; wcsncpy(q, __wargv[2], 127); double c = maintenant(); chercher(); double e = maintenant();
    fwprintf(f, L"« %ls » : %d applis lues en %.0f ms, recherche en %.2f ms\n", q, n, (b - a) * 1000, (e - c) * 1000); for (int i = 0; i < nVus; i++) fwprintf(f, L"  %d. %ls (%ls)\n", i + 1, vus[i]->nom, vus[i]->sorte == APPLI ? vus[i]->id : L"-"); fclose(f); return 0; }
  if (__argc > 2 && !wcscmp(__wargv[1], L"--texte")) wcsncpy(q, __wargv[2], 127);
  HWND deja = FindWindowW(L"CYBEROS_LANCEUR", NULL); if (deja) { PostMessageW(deja, WM_KEYDOWN, VK_ESCAPE, 0); return 0; }   // la même touche ouvre et ferme
  POINT s; GetCursorPos(&s); HMONITOR mo = MonitorFromPoint(s, MONITOR_DEFAULTTOPRIMARY); MONITORINFO mi = { .cbSize = sizeof mi }; GetMonitorInfoW(mo, &mi);
  WNDCLASSW c = { .style = CS_DROPSHADOW, .lpfnWndProc = proc, .hInstance = inst, .lpszClassName = L"CYBEROS_LANCEUR", .hCursor = LoadCursorW(NULL, IDC_ARROW) }; RegisterClassW(&c);
  fen = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, c.lpszClassName, L"CyberOS, recherche", WS_POPUP, mi.rcWork.left + 10, mi.rcWork.top + 10, 100, 100, NULL, NULL, inst, NULL); if (!fen) return 2; dpi = GetDpiForWindow(fen);
  int coin = 2 /* arrondi */, sombre = 1; COLORREF bord = RGB(86, 66, 150); DwmSetWindowAttribute(fen, 33, &coin, sizeof coin); DwmSetWindowAttribute(fen, 20, &sombre, sizeof sombre); DwmSetWindowAttribute(fen, 34, &bord, sizeof bord);
  const wchar_t *police = L"Segoe UI Variable Text"; grand = CreateFontW(-P(22), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, police); normal = CreateFontW(-P(16), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, police); petit = CreateFontW(-P(13), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, police);
  int L = P(640), ecL = mi.rcWork.right - mi.rcWork.left, ecH = mi.rcWork.bottom - mi.rcWork.top; SetWindowPos(fen, HWND_TOPMOST, mi.rcWork.left + (ecL - L) / 2, mi.rcWork.top + ecH / 5, L, P(64), SWP_NOACTIVATE); ajuster(); ShowWindow(fen, SW_SHOW); SetForegroundWindow(fen); UpdateWindow(fen);
  wchar_t v[300]; if (GetEnvironmentVariableW(L"CYBEROS_TEMPS", v, 300)) { FILE *f = _wfopen(v, L"a"); if (f) { FILETIME cr, x, k, u, n; GetProcessTimes(GetCurrentProcess(), &cr, &x, &k, &u); GetSystemTimePreciseAsFileTime(&n); fprintf(f, "fenetre visible %.0f ms apres le lancement\n", (((ULONGLONG)n.dwHighDateTime << 32 | n.dwLowDateTime) - ((ULONGLONG)cr.dwHighDateTime << 32 | cr.dwLowDateTime)) / 1e4); fclose(f); } }
  CloseHandle(CreateThread(NULL, 0, relire, NULL, 0, NULL)); MSG m; while (GetMessageW(&m, NULL, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); } return 0;
}
