// cyberos_jeu.exe : quand un jeu démarre, le reste du PC se fait petit ; quand il se ferme, tout revient comme avant.
//   cyberos_jeu.exe            veille en fond : aucune fenêtre, aucun travail tant qu'aucun jeu n'est lancé
//   cyberos_jeu.exe --arret    arrête celui qui veille, et remet tout comme avant
// Réglages : %LOCALAPPDATA%\CyberOS\jeu.txt (créé au premier lancement). Journal des parties : jeu_journal.txt, au même endroit.
// Anti-triche : aucun crochet, aucune injection, aucun fichier de jeu touché. Un jeu est seulement reconnu à l'endroit où il est rangé,
// avec le droit le plus faible de Windows (celui du Gestionnaire des tâches). Rien n'est jamais réglé sur le jeu lui-même.
// Compiler : x86_64-w64-mingw32-gcc -std=c11 -O2 -s -municode -mwindows -o cyberos_jeu.exe jeu.c -lpowrprof -lshlwapi -lntdll -ladvapi32
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <winternl.h>
#include <tlhelp32.h>
#include <powrprof.h>
#include <shlwapi.h>
#include <shlobj.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <math.h>
#include <stddef.h>

// Fonctions de Windows 10 et 11 que tous les compilateurs libres ne déclarent pas encore
WINBASEAPI WINBOOL WINAPI GetSystemCpuSetInformation(PSYSTEM_CPU_SET_INFORMATION, ULONG, PULONG, HANDLE, ULONG);
WINBASEAPI WINBOOL WINAPI GetProcessDefaultCpuSets(HANDLE, PULONG, ULONG, PULONG);
WINBASEAPI WINBOOL WINAPI SetProcessDefaultCpuSets(HANDLE, const ULONG *, ULONG);

#define CLASSE L"CYBEROS_JEU"
#define MAXP 512
typedef struct { wchar_t n[64]; } NOM;
typedef struct { NOM l[128]; int n; } LISTE;
typedef struct { DWORD pid; ULONGLONG cree; DWORD prio; ULONG masque, etat; int range; ULONGLONG t0; wchar_t nom[64]; } RALENTI;
typedef struct { wchar_t nom[64], exe[1024], cmd[4096], dossier[MAX_PATH]; int cache; } FERME;

static LISTE ralentir, fermer, jeux, pasUnJeu;
static int veutAlim = 1, veutMemoire = 1, veutCoins = 1, bavard;
static UINT toucheMod = MOD_ALT, toucheCle = VK_SPACE; static wchar_t lanceur[MAX_PATH];   // la recherche de CyberOS, ouverte par une touche, sauf pendant une partie
static ULONG coins[32]; static int nCoins, nCoeursCoins, nCoeurs;   // les quelques cœurs laissés aux programmes calmés
static RALENTI lents[MAXP]; static int nLents;
static FERME fermes[16]; static int nFermes;
static wchar_t dossier[MAX_PATH], jeuNom[64]; static DWORD jeuPid; static ULONGLONG jeuCree, debut, tJeu; static LONGLONG idle0, total0;
static HWND jeuFen; static int devant, plus;   // fenêtre du jeu ; elle est à l'écran ; nombre de programmes calmés au début
static wchar_t libre[64];                      // le programme dont tu te sers pendant que le jeu reste à l'écran (deuxième écran) : lui n'est jamais calmé
static GUID alimAvant; static int alimChangee;
static HWND fen;

static const wchar_t DEFAUT[] =
L"# Mode jeu de CyberOS. Une ligne par programme ; tout ce qui suit un # est ignoré.\r\n"
L"# Change ce fichier quand tu veux : il est relu au début de chaque partie.\r\n\r\n"
L"[ralentir]   # passent en mode efficacité quand le jeu est à l'écran. Celui dont tu te sers sur l'autre écran n'est pas touché\r\n"
L"chrome.exe\r\nmsedge.exe\r\nmsedgewebview2.exe\r\nfirefox.exe\r\nbrave.exe\r\nopera.exe\r\nOneDrive.exe\r\nms-teams.exe\r\nEpicGamesLauncher.exe\r\nEpicWebHelper.exe\r\nGalaxyClient.exe\r\nBattle.net.exe\r\nCode.exe\r\nclaude.exe\r\nllama-server.exe\r\nollama.exe\r\n\r\n"
L"[fermer]     # fermés au début de la partie, relancés à la fin. Enlève le # devant ceux que tu veux\r\n"
L"# llama-server.exe\r\n# ollama.exe\r\n\r\n"
L"[jeux]       # à prendre pour un jeu, en plus de ceux que CyberOS reconnaît tout seul\r\n\r\n"
L"[pas-un-jeu]\r\nwallpaper32.exe\r\nwallpaper64.exe\r\nUnrealCEFSubProcess.exe\r\nCrashReportClient.exe\r\n\r\n"
L"[reglages]\r\nalimentation=oui   # Performances élevées pendant la partie, puis le réglage d'avant\r\nmemoire=oui        # rend de la mémoire au jeu s'il en reste moins d'un quart\r\ncoeurs=oui         # range les programmes calmés sur un quart des cœurs, les moins rapides ; le jeu garde le droit d'aller partout\r\nrecherche=alt+espace   # ouvre la recherche de CyberOS. « non » pour la couper. Exemples : ctrl+alt+espace, ctrl+alt+r\r\nbavard=non         # oui : note dans le journal chaque programme qui passe au premier plan\r\n";

// Jamais touchés, même s'ils sont écrits dans la liste : Windows, le son, l'affichage, la protection et les anti-triche
static const wchar_t *JAMAIS[] = { L"system", L"registry", L"smss.exe", L"csrss.exe", L"wininit.exe", L"winlogon.exe", L"services.exe", L"lsass.exe", L"svchost.exe", L"dwm.exe", L"explorer.exe", L"audiodg.exe", L"fontdrvhost.exe", L"ctfmon.exe",
  L"msmpeng.exe", L"nissrv.exe", L"mpdefendercoreservice.exe", L"securityhealthservice.exe", L"sihost.exe", L"easyanticheat", L"beservice", L"vgc.exe", L"vgtray.exe", L"faceit", L"cyberos_" };
// Dossiers où les boutiques rangent leurs jeux, et ce qui n'en est pas un dans ces mêmes dossiers
static const wchar_t *DOSSIERS[] = { L"\\steamapps\\common\\", L"\\XboxGames\\", L"\\Epic Games\\", L"\\Riot Games\\", L"\\World of Warcraft\\", L"\\Overwatch\\", L"\\Diablo", L"\\Call of Duty\\", L"\\Roblox\\Versions\\", L"\\EA Games\\", L"\\Origin Games\\",
  L"\\Ubisoft Game Launcher\\games\\", L"\\GOG Galaxy\\Games\\", L"\\GOG Games\\", L"\\Rockstar Games\\", L"\\FortniteGame\\", L"\\runtime\\java-runtime-" };
static const wchar_t *SAUF[] = { L"\\Epic Games\\Launcher\\", L"\\Epic Online Services\\", L"\\Riot Client\\", L"\\Rockstar Games\\Launcher\\", L"\\Rockstar Games\\Social Club\\", L"\\Steamworks Shared\\", L"\\SteamVR\\", L"\\EasyAntiCheat\\", L"\\BattlEye\\", L"\\_CommonRedist\\" };

static void journal(const wchar_t *f, ...) {
  wchar_t w[1024], p[MAX_PATH]; char u[3072]; SYSTEMTIME t; GetLocalTime(&t); int k = swprintf(w, 64, L"%04d-%02d-%02d %02d:%02d:%02d  ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
  va_list a; va_start(a, f); int n = _vsnwprintf(w + k, 1020 - k, f, a); va_end(a); if (n < 0) n = 1020 - k; wcscpy(w + k + n, L"\r\n");
  swprintf(p, MAX_PATH, L"%ls\\jeu_journal.txt", dossier); HANDLE h = CreateFileW(p, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS, 0, NULL); if (h == INVALID_HANDLE_VALUE) return;
  DWORD e; int o = WideCharToMultiByte(CP_UTF8, 0, w, -1, u, sizeof u, NULL, NULL); if (o > 1) WriteFile(h, u, o - 1, &e, NULL); CloseHandle(h);
}
static int dans(const LISTE *l, const wchar_t *n) { for (int i = 0; i < l->n; i++) if (!_wcsicmp(l->l[i].n, n)) return 1; return 0; }
static int intouchable(const wchar_t *n) { for (size_t i = 0; i < ARRAYSIZE(JAMAIS); i++) if (StrStrIW(n, JAMAIS[i]) == n) return 1; return 0; }

static void lireReglages(void) {
  wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\jeu.txt", dossier); ralentir.n = fermer.n = jeux.n = pasUnJeu.n = 0; veutAlim = veutMemoire = veutCoins = 1; bavard = 0;
  HANDLE h = CreateFileW(p, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL); DWORD e;
  if (h == INVALID_HANDLE_VALUE) { h = CreateFileW(p, GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL); if (h != INVALID_HANDLE_VALUE) { char u[8192]; int o = WideCharToMultiByte(CP_UTF8, 0, DEFAUT, -1, u, sizeof u, NULL, NULL); WriteFile(h, "\xEF\xBB\xBF", 3, &e, NULL); WriteFile(h, u, o - 1, &e, NULL); CloseHandle(h); }
    h = CreateFileW(p, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL); if (h == INVALID_HANDLE_VALUE) return; }
  static char u[65536]; static wchar_t w[65536]; DWORD n = 0; ReadFile(h, u, sizeof u - 1, &n, NULL); CloseHandle(h); u[n] = 0;
  char *s = u; if (!memcmp(s, "\xEF\xBB\xBF", 3)) s += 3; MultiByteToWideChar(CP_UTF8, 0, s, -1, w, ARRAYSIZE(w));
  LISTE *l = NULL; int reg = 0; wchar_t *ctx = NULL;
  for (wchar_t *x = wcstok_s(w, L"\r\n", &ctx); x; x = wcstok_s(NULL, L"\r\n", &ctx)) {
    wchar_t *d = wcschr(x, L'#'); if (d) *d = 0; StrTrimW(x, L" \t"); if (!*x) continue;
    if (*x == L'[') { reg = !_wcsnicmp(x, L"[reglages]", 10); l = !_wcsnicmp(x, L"[ralentir]", 10) ? &ralentir : !_wcsnicmp(x, L"[fermer]", 8) ? &fermer : !_wcsnicmp(x, L"[jeux]", 6) ? &jeux : !_wcsnicmp(x, L"[pas-un-jeu]", 12) ? &pasUnJeu : NULL; continue; }
    if (reg) { int oui = StrStrIW(x, L"=oui") || StrStrIW(x, L"= oui"); if (!_wcsnicmp(x, L"alimentation", 12)) veutAlim = oui; else if (!_wcsnicmp(x, L"memoire", 7)) veutMemoire = oui; else if (!_wcsnicmp(x, L"coeurs", 6)) veutCoins = oui; else if (!_wcsnicmp(x, L"bavard", 6)) bavard = oui;
      else if (!_wcsnicmp(x, L"recherche", 9)) { wchar_t *v = wcsrchr(x, L'+'); v = v ? v + 1 : wcschr(x, L'=') + 1; while (v && *v == L' ') v++; toucheMod = (StrStrIW(x, L"alt") ? MOD_ALT : 0) | (StrStrIW(x, L"ctrl") ? MOD_CONTROL : 0) | (StrStrIW(x, L"maj") ? MOD_SHIFT : 0); toucheCle = !toucheMod || !v ? 0 : !_wcsnicmp(v, L"espace", 6) ? VK_SPACE : (UINT)towupper(*v); } }
    else if (l && l->n < 128) { wcsncpy(l->l[l->n].n, x, 63); l->l[l->n++].n[63] = 0; }
  }
}

static ULONGLONG enU(FILETIME f) { return ((ULONGLONG)f.dwHighDateTime << 32) | f.dwLowDateTime; }
static ULONGLONG naissance(HANDLE h, ULONGLONG *temps) { FILETIME c, x, k, u; if (!GetProcessTimes(h, &c, &x, &k, &u)) return 0; if (temps) *temps = enU(k) + enU(u); return enU(c); }
static int chemin(DWORD pid, wchar_t *c, DWORD n, ULONGLONG *cree, ULONGLONG *temps) {
  HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid); if (!h) return 0;
  int ok = QueryFullProcessImageNameW(h, 0, c, &n); if (cree) *cree = naissance(h, temps); CloseHandle(h); return ok;
}
// Windows tient sa propre liste des jeux qu'il a reconnus (celle de la Game Bar)
static int connuDeWindows(const wchar_t *c) {
  HKEY k; int oui = 0; if (RegOpenKeyExW(HKEY_CURRENT_USER, L"System\\GameConfigStore\\Children", 0, KEY_READ, &k)) return 0;
  wchar_t n[128]; DWORD t = 128; for (DWORD i = 0; !oui && !RegEnumKeyExW(k, i, n, &t, NULL, NULL, NULL, NULL); i++, t = 128) { wchar_t v[MAX_PATH] = L""; DWORD o = sizeof v - 2; if (!RegGetValueW(k, n, L"MatchedExeFullPath", RRF_RT_REG_SZ, NULL, v, &o) && !_wcsicmp(v, c)) oui = 1; }
  RegCloseKey(k); return oui;
}
static int estUnJeu(const wchar_t *c) {
  const wchar_t *n = PathFindFileNameW(c); if (dans(&pasUnJeu, n) || intouchable(n)) return 0; if (dans(&jeux, n)) return 1;
  for (size_t i = 0; i < ARRAYSIZE(SAUF); i++) if (StrStrIW(c, SAUF[i])) return 0;
  for (size_t i = 0; i < ARRAYSIZE(DOSSIERS); i++) if (StrStrIW(c, DOSSIERS[i])) return 1;
  return connuDeWindows(c);
}

// Ce qui reste à remettre est écrit sur le disque : si ce programme est tué en pleine partie, le lancement suivant remet tout
static void noterReste(void) {
  wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\jeu_a_remettre.bin", dossier); if (!nLents && !alimChangee) { DeleteFileW(p); return; }
  HANDLE h = CreateFileW(p, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL); if (h == INVALID_HANDLE_VALUE) return; DWORD e;
  WriteFile(h, &alimChangee, sizeof alimChangee, &e, NULL); WriteFile(h, &alimAvant, sizeof alimAvant, &e, NULL); WriteFile(h, &nLents, sizeof nLents, &e, NULL); WriteFile(h, lents, nLents * sizeof *lents, &e, NULL); CloseHandle(h);
}
static void lireReste(void) {
  wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\jeu_a_remettre.bin", dossier); HANDLE h = CreateFileW(p, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL); if (h == INVALID_HANDLE_VALUE) return; DWORD e;
  int ok = ReadFile(h, &alimChangee, sizeof alimChangee, &e, NULL) && ReadFile(h, &alimAvant, sizeof alimAvant, &e, NULL) && ReadFile(h, &nLents, sizeof nLents, &e, NULL) && nLents >= 0 && nLents <= MAXP && ReadFile(h, lents, nLents * sizeof *lents, &e, NULL) && e == nLents * sizeof *lents;
  CloseHandle(h); if (!ok) nLents = alimChangee = 0;
}

// Un cœur partage ses ressources entre ses deux fils : un programme de fond, même en priorité basse, ralentit le jeu qui tourne sur l'autre fil.
// On range donc les programmes calmés sur un quart des cœurs, les moins rapides selon Windows. Le jeu, lui, n'est limité à rien.
typedef struct { int groupe, coeur, classe, rang, n; ULONG id[8]; } COEUR;
static int parRang(const void *a, const void *b) { const COEUR *x = a, *y = b; return x->classe != y->classe ? x->classe - y->classe : x->rang != y->rang ? x->rang - y->rang : y->coeur - x->coeur; }
static void choisirCoins(void) {
  ULONG t = 0; GetSystemCpuSetInformation(NULL, 0, &t, GetCurrentProcess(), 0); BYTE *b = malloc(t + 64); static COEUR c[128]; int n = 0;
  if (!b || !GetSystemCpuSetInformation((PSYSTEM_CPU_SET_INFORMATION)b, t, &t, GetCurrentProcess(), 0)) { free(b); return; }
  for (BYTE *p = b; p < b + t; p += ((SYSTEM_CPU_SET_INFORMATION *)p)->Size) { SYSTEM_CPU_SET_INFORMATION *s = (void *)p; if (s->Type != CpuSetInformation) continue;
    int k = 0; while (k < n && !(c[k].groupe == s->CpuSet.Group && c[k].coeur == s->CpuSet.CoreIndex)) k++; if (k == 128) continue;
    if (k == n) { n++; c[k] = (COEUR){ .groupe = s->CpuSet.Group, .coeur = s->CpuSet.CoreIndex, .classe = s->CpuSet.EfficiencyClass, .rang = s->CpuSet.SchedulingClass }; }
    if (c[k].n < 8) c[k].id[c[k].n++] = s->CpuSet.Id; }
  free(b); nCoeurs = n; if (n < 2) return; qsort(c, n, sizeof *c, parRang); nCoeursCoins = max(1, n / 4); for (int i = 0; i < nCoeursCoins; i++) for (int j = 0; j < c[i].n && nCoins < 32; j++) coins[nCoins++] = c[i].id[j];
}
#define DROITS (PROCESS_SET_INFORMATION | PROCESS_SET_LIMITED_INFORMATION | PROCESS_QUERY_LIMITED_INFORMATION)

static ULONGLONG autresTemps;   // travail des programmes calmés, pendant la partie
static int regler(HANDLE h, DWORD prio, ULONG masque, ULONG etat) { PROCESS_POWER_THROTTLING_STATE s = { 1, masque, etat }; return SetPriorityClass(h, prio) && SetProcessInformation(h, ProcessPowerThrottling, &s, sizeof s); }
// Remet tout comme avant, ou seulement le programme nommé
static void remettreLents(const wchar_t *nom) {
  int reste = 0; for (int i = 0; i < nLents; i++) { if (nom && _wcsicmp(lents[i].nom, nom)) { lents[reste++] = lents[i]; continue; } HANDLE h = OpenProcess(DROITS, FALSE, lents[i].pid); if (!h) continue; ULONGLONG t = 0;
    if (naissance(h, &t) == lents[i].cree) { regler(h, lents[i].prio, lents[i].masque, lents[i].etat); if (lents[i].range) SetProcessDefaultCpuSets(h, NULL, 0); autresTemps += t - lents[i].t0; } CloseHandle(h); }
  nLents = reste;
}
static int calmer(void) {
  DWORD moi = GetCurrentProcessId(), ma = 0, s; ProcessIdToSessionId(moi, &ma); int nouveaux = 0; HANDLE p = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); if (p == INVALID_HANDLE_VALUE) return 0;
  PROCESSENTRY32W e = { .dwSize = sizeof e };
  for (BOOL b = Process32FirstW(p, &e); b && nLents < MAXP; b = Process32NextW(p, &e)) {
    if (e.th32ProcessID == moi || e.th32ProcessID == jeuPid || !dans(&ralentir, e.szExeFile) || intouchable(e.szExeFile) || !_wcsicmp(e.szExeFile, jeuNom) || (libre[0] && !_wcsicmp(e.szExeFile, libre)) || !ProcessIdToSessionId(e.th32ProcessID, &s) || s != ma) continue;
    int deja = 0; for (int i = 0; i < nLents; i++) if (lents[i].pid == e.th32ProcessID) deja = 1; if (deja) continue;
    HANDLE h = OpenProcess(DROITS, FALSE, e.th32ProcessID); if (!h) continue;
    RALENTI r = { .pid = e.th32ProcessID }; PROCESS_POWER_THROTTLING_STATE q = { .Version = 1 }; wcsncpy(r.nom, e.szExeFile, 63); r.cree = naissance(h, &r.t0); r.prio = GetPriorityClass(h); if (GetProcessInformation(h, ProcessPowerThrottling, &q, sizeof q)) { r.masque = q.ControlMask; r.etat = q.StateMask; }
    if (r.prio && regler(h, IDLE_PRIORITY_CLASS, PROCESS_POWER_THROTTLING_EXECUTION_SPEED, PROCESS_POWER_THROTTLING_EXECUTION_SPEED)) {
      ULONG v[32], k = 0; if (veutCoins && nCoins && GetProcessDefaultCpuSets(h, v, 32, &k) && !k) r.range = SetProcessDefaultCpuSets(h, coins, nCoins) != 0;
      lents[nLents++] = r; nouveaux++; }
    CloseHandle(h);
  }
  CloseHandle(p); return nouveaux;
}
// Peu de mémoire libre au début de la partie : les programmes calmés rendent celle dont ils ne se servent pas
static void rendreMemoire(void) {
  MEMORYSTATUSEX m = { .dwLength = sizeof m }; GlobalMemoryStatusEx(&m); if (!veutMemoire || m.ullAvailPhys > m.ullTotalPhys / 4) return; ULONGLONG avant = m.ullAvailPhys;
  for (int i = 0; i < nLents; i++) { HANDLE h = OpenProcess(PROCESS_SET_QUOTA | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, lents[i].pid); if (!h) continue; if (naissance(h, NULL) == lents[i].cree) SetProcessWorkingSetSize(h, (SIZE_T)-1, (SIZE_T)-1); CloseHandle(h); }
  GlobalMemoryStatusEx(&m); if (m.ullAvailPhys > avant) journal(L"  mémoire rendue au jeu : %llu Mo", (m.ullAvailPhys - avant) >> 20);
}

typedef struct { DWORD pid; int n; } CHERCHE;
static BOOL CALLBACK saluer(HWND w, LPARAM p) { CHERCHE *c = (CHERCHE *)p; DWORD q; GetWindowThreadProcessId(w, &q); if (q == c->pid && IsWindowVisible(w) && !GetWindow(w, GW_OWNER)) { PostMessageW(w, WM_CLOSE, 0, 0); c->n++; } return TRUE; }
static void dossierDe(HANDLE h, wchar_t *d) {   // dossier de travail, pour pouvoir relancer le programme à l'identique
  *d = 0; PROCESS_BASIC_INFORMATION b; SIZE_T n; if (NtQueryInformationProcess(h, ProcessBasicInformation, &b, sizeof b, NULL)) return;
  BYTE *param = NULL; if (!ReadProcessMemory(h, (BYTE *)b.PebBaseAddress + offsetof(PEB, ProcessParameters), &param, sizeof param, &n)) return;
  UNICODE_STRING u; if (!ReadProcessMemory(h, param + 0x38, &u, sizeof u, &n) || u.Length >= MAX_PATH * 2) return; if (ReadProcessMemory(h, u.Buffer, d, u.Length, &n)) d[u.Length / 2] = 0;
}
static void fermerTout(void) {
  if (!fermer.n) return;
  DWORD moi = GetCurrentProcessId(), ma = 0, s; ProcessIdToSessionId(moi, &ma); HANDLE p = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); if (p == INVALID_HANDLE_VALUE) return; PROCESSENTRY32W e = { .dwSize = sizeof e };
  for (BOOL b = Process32FirstW(p, &e); b && nFermes < 16; b = Process32NextW(p, &e)) {
    if (e.th32ProcessID == moi || e.th32ProcessID == jeuPid || !dans(&fermer, e.szExeFile) || intouchable(e.szExeFile) || !ProcessIdToSessionId(e.th32ProcessID, &s) || s != ma) continue;
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ | PROCESS_TERMINATE | SYNCHRONIZE, FALSE, e.th32ProcessID); if (!h) { journal(L"  pas pu fermer %ls", e.szExeFile); continue; }
    FERME f = {0}; wcsncpy(f.nom, e.szExeFile, 63); static BYTE t[16384]; ULONG n; if (!NtQueryInformationProcess(h, (PROCESSINFOCLASS)60, t, sizeof t, &n)) { UNICODE_STRING *u = (void *)t; int k = u->Length / 2; if (k < 4095) { memcpy(f.cmd, u->Buffer, k * 2); f.cmd[k] = 0; } }
    DWORD te = 1024; if (!QueryFullProcessImageNameW(h, 0, f.exe, &te)) f.exe[0] = 0;
    dossierDe(h, f.dossier);
    CHERCHE c = { e.th32ProcessID, 0 }; EnumWindows(saluer, (LPARAM)&c); int parti = 0;
    if (c.n) parti = WaitForSingleObject(h, 5000) == WAIT_OBJECT_0;   // une fenêtre : on lui demande poliment. Si elle refuse (travail à enregistrer), on la laisse
    else { f.cache = 1; if (AttachConsole(e.th32ProcessID)) { HWND cw = GetConsoleWindow(); f.cache = !cw || !IsWindowVisible(cw); SetConsoleCtrlHandler(NULL, TRUE); GenerateConsoleCtrlEvent(CTRL_C_EVENT, 0); parti = WaitForSingleObject(h, 3000) == WAIT_OBJECT_0; FreeConsole(); SetConsoleCtrlHandler(NULL, FALSE); }
      if (!parti) { TerminateProcess(h, 0); parti = WaitForSingleObject(h, 3000) == WAIT_OBJECT_0; } }
    CloseHandle(h); journal(parti ? L"  fermé : %ls" : L"  a refusé de se fermer, laissé ouvert : %ls", f.nom); if (parti && f.cmd[0]) fermes[nFermes++] = f;
  }
  CloseHandle(p);
}
static int tourne(const wchar_t *n) { HANDLE p = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); PROCESSENTRY32W e = { .dwSize = sizeof e }; int oui = 0; for (BOOL b = Process32FirstW(p, &e); b && !oui; b = Process32NextW(p, &e)) oui = !_wcsicmp(e.szExeFile, n); CloseHandle(p); return oui; }
static void relancer(void) {
  for (int i = 0; i < nFermes; i++) { FERME *f = &fermes[i]; if (tourne(f->nom)) continue; STARTUPINFOW s = { .cb = sizeof s, .dwFlags = STARTF_USESHOWWINDOW, .wShowWindow = SW_SHOWMINNOACTIVE }; PROCESS_INFORMATION q;
    if (CreateProcessW(f->exe[0] ? f->exe : NULL, f->cmd, NULL, NULL, FALSE, f->cache ? CREATE_NO_WINDOW : CREATE_NEW_CONSOLE, NULL, f->dossier[0] ? f->dossier : NULL, &s, &q)) { CloseHandle(q.hThread); CloseHandle(q.hProcess); journal(L"  relancé : %ls%ls", f->nom, f->cache ? L" (sans fenêtre, comme avant)" : L""); } else journal(L"  pas pu relancer %ls (erreur %lu)", f->nom, GetLastError()); }
  nFermes = 0;
}

static void alimentation(int jeu) {
  if (jeu) { GUID *g; if (!veutAlim || alimChangee || PowerGetActiveScheme(NULL, &g)) return; alimAvant = *g; LocalFree(g); static const GUID HAUT = { 0x8c5e7fda, 0xe8bf, 0x4a96, { 0x9a, 0x85, 0xa6, 0xe2, 0x3a, 0x8c, 0x63, 0x5c } };
    if (!IsEqualGUID(&alimAvant, &HAUT) && !PowerSetActiveScheme(NULL, &HAUT)) alimChangee = 1; }
  else if (alimChangee) { PowerSetActiveScheme(NULL, &alimAvant); alimChangee = 0; }
}
static void temps(LONGLONG *i, LONGLONG *t) { FILETIME a, k, u; GetSystemTimes(&a, &k, &u); *i = enU(a); *t = enU(k) + enU(u); }

static void debutPartie(DWORD pid, ULONGLONG cree, const wchar_t *c, ULONGLONG tj) {
  lireReglages(); if (!estUnJeu(c)) return; jeuPid = pid; jeuCree = cree; tJeu = tj; wcsncpy(jeuNom, PathFindFileNameW(c), 63); debut = GetTickCount64(); autresTemps = 0; temps(&idle0, &total0); devant = 1;
  journal(L"%ls : début de la partie", jeuNom); plus = calmer(); alimentation(1); noterReste(); { wchar_t q[96] = L""; if (plus && veutCoins && nCoins) swprintf(q, 96, L", rangés sur %d cœur%ls sur %d", nCoeursCoins, nCoeursCoins > 1 ? L"s" : L"", nCoeurs); journal(L"  %d programmes calmés%ls%ls", plus, q, alimChangee ? L", alimentation : Performances élevées" : L""); } fermerTout(); rendreMemoire(); SetTimer(fen, 1, 5000, NULL);
}
static void finPartie(int arretDeWindows) {
  LONGLONG i, t; temps(&i, &t); double duree = (GetTickCount64() - debut) / 1000.0; double occupe = (double)((t - total0) - (i - idle0)) / 1e7; SYSTEM_INFO s; GetSystemInfo(&s);
  remettreLents(NULL); alimentation(0); noterReste(); KillTimer(fen, 1); libre[0] = 0; double aJeu = tJeu / 1e7; jeuPid = 0; devant = 0;
  journal(L"%ls : fin après %.0f min %02.0f s. Le reste du PC a pris %.1f %% du processeur, dont %.1f %% pour les programmes calmés", jeuNom, floor(duree / 60), fmod(duree, 60), max(0, (occupe - aJeu) / duree / s.dwNumberOfProcessors * 100), autresTemps / 1e7 / duree / s.dwNumberOfProcessors * 100); if (!arretDeWindows) relancer(); jeuNom[0] = 0;
  SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
}
static ULONGLONG tPremier;
// Pendant une partie, la touche est rendue au jeu
static void touche(int active) {
  UnregisterHotKey(fen, 1); if (!active || !toucheCle || !lanceur[0]) return;
  if (!RegisterHotKey(fen, 1, toucheMod | MOD_NOREPEAT, toucheCle)) { static int dit; int ok = RegisterHotKey(fen, 1, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, VK_SPACE) != 0; if (!dit++) journal(L"la touche de la recherche est déjà prise par un autre programme%ls", ok ? L" : c'est Ctrl + Alt + Espace" : L" : choisis-en une autre dans jeu.txt"); }
}
static void ouvrirRecherche(void) {
  STARTUPINFOW s = { .cb = sizeof s }; PROCESS_INFORMATION p; wchar_t c[MAX_PATH + 4]; swprintf(c, MAX_PATH + 4, L"\"%ls\"", lanceur);
  if (CreateProcessW(lanceur, c, NULL, NULL, FALSE, 0, NULL, NULL, &s, &p)) { AllowSetForegroundWindow(p.dwProcessId); CloseHandle(p.hThread); CloseHandle(p.hProcess); }
}
static void regarder(HWND w) {
  DWORD pid = 0; GetWindowThreadProcessId(w, &pid); if (!pid || pid == GetCurrentProcessId()) return;
  static DWORD dernier; if (bavard && pid != dernier) { dernier = pid; wchar_t c[1024] = L"?"; chemin(pid, c, 1024, NULL, NULL); journal(L"  au premier plan : %ls (%lu)", PathFindFileNameW(c), pid); }
  if (jeuPid) {
    // Jeu réduit : tout redevient normal. Jeu encore à l'écran, mais tu te sers d'un autre programme (deuxième écran) : lui seul redevient normal
    if (pid == jeuPid) jeuFen = w;
    int d = pid == jeuPid || (IsWindowVisible(jeuFen) && !IsIconic(jeuFen)); wchar_t c[1024] = L"", n[64] = L""; if (d && pid != jeuPid && chemin(pid, c, 1024, NULL, NULL)) wcsncpy(n, PathFindFileNameW(c), 63);
    if (d == devant && !_wcsicmp(n, libre)) return;
    devant = d; wcscpy(libre, n); if (!d) remettreLents(NULL); else { if (libre[0]) remettreLents(libre); calmer(); } noterReste(); return; }
  wchar_t c[1024]; ULONGLONG cr = 0, t = 0; if (chemin(pid, c, 1024, &cr, &t) && cr && estUnJeu(c)) { tPremier = t; jeuFen = w; debutPartie(pid, cr, c, 0); if (jeuPid) touche(0); }
}
static void CALLBACK devantChange(HWINEVENTHOOK a, DWORD ev, HWND w, LONG o, LONG k, DWORD f, DWORD t) { (void)a; (void)ev; (void)k; (void)f; (void)t; if (o == OBJID_WINDOW && w) regarder(w); }
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
  if (m == WM_TIMER) { wchar_t c[1024]; ULONGLONG cr = 0, t = 0; if (!chemin(jeuPid, c, 1024, &cr, &t) || cr != jeuCree) { finPartie(0); touche(1); HWND f = GetForegroundWindow(); if (f) regarder(f); } else { tJeu = t - tPremier; HWND f = GetForegroundWindow(); if (f) regarder(f); static int tour; if (devant && ++tour % 3 == 0 && calmer()) noterReste(); } return 0; }   // programmes ouverts depuis : cherchés toutes les 15 s
  if (m == WM_HOTKEY) { ouvrirRecherche(); return 0; }
  if (m == WM_ENDSESSION && !a) return 0;
  if (m == WM_CLOSE || m == WM_ENDSESSION) { if (jeuPid) finPartie(m == WM_ENDSESSION); DestroyWindow(w); return 0; }
  if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
  return DefWindowProcW(w, m, a, b);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE av, PWSTR ligne, int vue) {
  (void)av; (void)vue;
  if (StrStrIW(ligne, L"--arret")) { HWND w = FindWindowW(CLASSE, NULL); if (!w) return 0; DWORD q; GetWindowThreadProcessId(w, &q); HANDLE h = OpenProcess(SYNCHRONIZE, FALSE, q); PostMessageW(w, WM_CLOSE, 0, 0); int r = h ? WaitForSingleObject(h, 20000) != WAIT_OBJECT_0 : 0; if (h) CloseHandle(h); return r; }
  CreateMutexW(NULL, FALSE, L"Local\\CYBEROS_JEU"); if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
  if (!GetEnvironmentVariableW(L"CYBEROS_DOSSIER", dossier, MAX_PATH)) { wchar_t *l = NULL; SHGetKnownFolderPath(&FOLDERID_LocalAppData, 0, NULL, &l); swprintf(dossier, MAX_PATH, L"%ls\\CyberOS", l ? l : L"."); CoTaskMemFree(l); }
  CreateDirectoryW(dossier, NULL); choisirCoins(); lireReglages(); lireReste(); if (nLents || alimChangee) { journal(L"arrêt brutal la dernière fois : tout est remis comme avant"); remettreLents(NULL); alimentation(0); noterReste(); }
  WNDCLASSW c = { .lpfnWndProc = proc, .hInstance = inst, .lpszClassName = CLASSE }; RegisterClassW(&c); fen = CreateWindowExW(WS_EX_TOOLWINDOW, CLASSE, L"CyberOS, mode jeu", WS_POPUP, 0, 0, 0, 0, NULL, NULL, inst, NULL); if (!fen) return 2;
  PROCESS_POWER_THROTTLING_STATE s = { 1, PROCESS_POWER_THROTTLING_EXECUTION_SPEED, PROCESS_POWER_THROTTLING_EXECUTION_SPEED }; SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &s, sizeof s);
  HWINEVENTHOOK h = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, NULL, devantChange, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS); if (!h) return 3;
  // La recherche est rangée à côté de ce programme
  GetModuleFileNameW(NULL, lanceur, MAX_PATH); PathRemoveFileSpecW(lanceur); PathAppendW(lanceur, L"cyberos_lanceur.exe"); if (!PathFileExistsW(lanceur)) lanceur[0] = 0; touche(1);
  HWND f = GetForegroundWindow(); if (f) regarder(f); SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
  MSG m; while (GetMessageW(&m, NULL, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
  UnhookWinEvent(h); return 0;
}
