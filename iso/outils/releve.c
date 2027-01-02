// releve.exe : mesure ce que Windows fait tout seul, sans peser lui-même (moins de 2 Mo, aucune fenêtre).
//   releve.exe <nom> <attente en s> <durée en s> [fichier]
// Programmes, services, mémoire, travail de fond, disque, réseau, puis régularité : réveils à 1 ms et images à 240 par seconde.
// Compiler : x86_64-w64-mingw32-gcc -std=c11 -O2 -s -municode -o releve.exe releve.c -ladvapi32 -liphlpapi -lwinmm -lntdll -lpsapi
#define _WIN32_WINNT 0x0A00
#include <winsock2.h>
#include <ws2ipdef.h>
#include <windows.h>
#include <winternl.h>
#include <iphlpapi.h>
#include <netioapi.h>
#include <psapi.h>
#include <timeapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

typedef struct { ULONG suivant, fils; LARGE_INTEGER wsPrive; ULONG fautes, filsMax; ULONGLONG cycles; LARGE_INTEGER cree, user, noyau; UNICODE_STRING nom; LONG prio; HANDLE pid, parent; ULONG poignees, session; ULONG_PTR cle;
  SIZE_T virtMax, virt; ULONG pages; SIZE_T wsMax, ws, a, b, c, d, pf, pfMax, prive; LARGE_INTEGER nLus, nEcrits, nAutres, lus, ecrits, autres; } PROG;
typedef struct { DWORD pid; LONGLONG cree, temps, ecrits; SIZE_T prive, ws; ULONG fils, poignees; wchar_t nom[64]; wchar_t services[200]; } LIGNE;
typedef struct { LIGNE *l; int n; LONGLONG idle, total; ULONG bascules, appels; LONGLONG ecrits, lus; ULONG64 recu, envoye; double t; ULONG fils, poignees; } ETAT;

static HANDLE fichier = INVALID_HANDLE_VALUE, serie = INVALID_HANDLE_VALUE;
static void dire(const wchar_t *f, ...) {
  wchar_t w[2048]; char u[4096]; va_list a; va_start(a, f); int n = _vsnwprintf(w, 2045, f, a); va_end(a); if (n < 0) n = 2045; w[n++] = '\r'; w[n++] = '\n';
  DWORD e; int k = WideCharToMultiByte(CP_UTF8, 0, w, n, u, sizeof u, NULL, NULL);
  if (fichier != INVALID_HANDLE_VALUE) WriteFile(fichier, u, k, &e, NULL);
  if (serie != INVALID_HANDLE_VALUE) WriteFile(serie, u, k, &e, NULL);
  HANDLE s = GetStdHandle(STD_OUTPUT_HANDLE); if (s && s != INVALID_HANDLE_VALUE) WriteFile(s, u, k, &e, NULL);
}
static double maintenant(void) { static LARGE_INTEGER f; LARGE_INTEGER t; if (!f.QuadPart) QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return (double)t.QuadPart / f.QuadPart; }

static ETAT prendre(void) {
  ETAT e = {0}; ULONG n = 1 << 20, r; BYTE *b = NULL; NTSTATUS s;
  do { b = realloc(b, n); s = NtQuerySystemInformation(SystemProcessInformation, b, n, &r); n *= 2; } while (s == (NTSTATUS)0xC0000004);
  e.t = maintenant(); e.l = calloc(2048, sizeof(LIGNE));
  for (PROG *p = (PROG *)b; ; p = (PROG *)((BYTE *)p + p->suivant)) {
    if (p->pid && e.n < 2048) { LIGNE *l = &e.l[e.n++]; l->pid = (DWORD)(ULONG_PTR)p->pid; l->cree = p->cree.QuadPart; l->temps = p->user.QuadPart + p->noyau.QuadPart; l->ecrits = p->ecrits.QuadPart; l->prive = p->prive; l->ws = p->ws; l->fils = p->fils; l->poignees = p->poignees;
      int k = p->nom.Length / 2; if (k > 63) k = 63; memcpy(l->nom, p->nom.Buffer, k * 2); e.fils += p->fils; e.poignees += p->poignees; }
    if (!p->suivant) break;
  }
  free(b); FILETIME i, k, u; GetSystemTimes(&i, &k, &u);
  e.idle = ((LONGLONG)i.dwHighDateTime << 32) | i.dwLowDateTime; e.total = (((LONGLONG)k.dwHighDateTime << 32) | k.dwLowDateTime) + (((LONGLONG)u.dwHighDateTime << 32) | u.dwLowDateTime);
  BYTE q[1024] = {0}; if (!NtQuerySystemInformation(SystemPerformanceInformation, q, sizeof q, &r)) { e.lus = *(LONGLONG *)(q + 8); e.ecrits = *(LONGLONG *)(q + 16); e.bascules = *(ULONG *)(q + 296); e.appels = *(ULONG *)(q + 308); }
  MIB_IF_TABLE2 *m = NULL; if (!GetIfTable2(&m) && m) { for (ULONG j = 0; j < m->NumEntries; j++) if (m->Table[j].InterfaceAndOperStatusFlags.HardwareInterface && !m->Table[j].InterfaceAndOperStatusFlags.FilterInterface) { e.recu += m->Table[j].InOctets; e.envoye += m->Table[j].OutOctets; } FreeMibTable(m); }
  return e;
}
static int services(ETAT *e) {
  SC_HANDLE g = OpenSCManagerW(NULL, NULL, SC_MANAGER_ENUMERATE_SERVICE); if (!g) return -1;
  DWORD besoin = 0, n = 0, h = 0; EnumServicesStatusExW(g, SC_ENUM_PROCESS_INFO, SERVICE_WIN32, SERVICE_ACTIVE, NULL, 0, &besoin, &n, &h, NULL); BYTE *b = malloc(besoin += 65536); h = 0;
  if (!EnumServicesStatusExW(g, SC_ENUM_PROCESS_INFO, SERVICE_WIN32, SERVICE_ACTIVE, b, besoin, &besoin, &n, &h, NULL)) n = 0;
  ENUM_SERVICE_STATUS_PROCESSW *s = (void *)b;
  if (e) for (DWORD i = 0; i < n; i++) for (int j = 0; j < e->n; j++) if (e->l[j].pid == s[i].ServiceStatusProcess.dwProcessId) { LIGNE *l = &e->l[j]; if (wcslen(l->services) + wcslen(s[i].lpServiceName) < 196) { if (l->services[0]) wcscat(l->services, L"+"); wcscat(l->services, s[i].lpServiceName); } }
  free(b); CloseServiceHandle(g); return (int)n;
}
static int cmpd(const void *a, const void *b) { double x = *(double *)a, y = *(double *)b; return x < y ? -1 : x > y; }
static int parTemps(const void *a, const void *b) { LONGLONG x = ((LIGNE *)a)->temps, y = ((LIGNE *)b)->temps; return x < y ? 1 : x > y ? -1 : 0; }
static int parPrive(const void *a, const void *b) { SIZE_T x = ((LIGNE *)a)->prive, y = ((LIGNE *)b)->prive; return x < y ? 1 : x > y ? -1 : 0; }

static volatile double puits;
static double calcul(int n) { double x = 1.000001, s = 0; for (int i = 0; i < n; i++) { s += sqrt(x * i + 1.0); x = x * 1.0000001 + 1e-9; } return s; }
typedef struct { int n; double t; } TRAVAIL;
static DWORD WINAPI bosser(void *p) { TRAVAIL *t = p; double a = maintenant(); puits += calcul(t->n); t->t = maintenant() - a; return 0; }

int wmain(int argc, wchar_t **argv) {
  const wchar_t *nom = argc > 1 ? argv[1] : L"essai"; int attente = argc > 2 ? _wtoi(argv[2]) : 0, duree = argc > 3 ? _wtoi(argv[3]) : 10;
  if (argc > 4) { fichier = CreateFileW(argv[4], FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS, 0, NULL); }
  if (GetEnvironmentVariableW(L"CYBEROS_SERIE", NULL, 0) || argc > 5) { serie = CreateFileW(L"\\\\.\\COM1", GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL); if (serie != INVALID_HANDLE_VALUE) { DCB d = { .DCBlength = sizeof d }; GetCommState(serie, &d); d.BaudRate = CBR_115200; d.ByteSize = 8; d.Parity = NOPARITY; d.StopBits = ONESTOPBIT; SetCommState(serie, &d); } }
  SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1); Sleep(attente * 1000);

  // 1. Au repos : ce que Windows fait tout seul
  ETAT a = prendre(); double engage = 0, libre = 0, noyauP = 0, noyauN = 0, proc = 0, fils = 0, poi = 0; int k = 0; double total = 0, cache = 0;
  for (int i = 0; i < duree; i += 5) { Sleep(5000); PERFORMANCE_INFORMATION p = { sizeof p }; GetPerformanceInfo(&p, sizeof p); double m = p.PageSize / 1048576.0; engage += p.CommitTotal * m; libre += p.PhysicalAvailable * m; noyauP += p.KernelPaged * m; noyauN += p.KernelNonpaged * m; cache += p.SystemCache * m; total = p.PhysicalTotal * m; proc += p.ProcessCount; fils += p.ThreadCount; poi += p.HandleCount; k++; }
  ETAT b = prendre(); int ns = services(&b); double dt = b.t - a.t; SYSTEM_INFO si; GetSystemInfo(&si); int c = si.dwNumberOfProcessors; double occupe = ((b.total - a.total) - (b.idle - a.idle)) / 1e7;
  ULARGE_INTEGER dispo, taille, reste; GetDiskFreeSpaceExW(L"C:\\", &dispo, &taille, &reste); DWORD moi = GetCurrentProcessId();
  dire(L"RELEVE;%ls;programmes=%.0f;services=%d;fils=%.0f;poignees=%.0f;reserveMo=%.0f;occupeMo=%.0f;noyauMo=%.0f;processeurS=%.1f;processeurPct=%.2f;bascules=%.0f;appels=%.0f;ecritMo=%.1f;luMo=%.1f;recuKo=%.0f;envoyeKo=%.0f;disqueGo=%.2f;allumeS=%.0f;totalMo=%.0f", nom, proc / k - 1, ns, fils / k, poi / k, engage / k, total - libre / k, (noyauP + noyauN) / k,
    occupe, occupe / dt / c * 100, (ULONG)(b.bascules - a.bascules) / dt, (ULONG)(b.appels - a.appels) / dt, (b.ecrits - a.ecrits) / 1048576.0, (b.lus - a.lus) / 1048576.0, (b.recu - a.recu) / 1024.0, (b.envoye - a.envoye) / 1024.0, (taille.QuadPart - reste.QuadPart) / 1073741824.0, GetTickCount64() / 1000.0, total);
  for (int i = 0; i < b.n; i++) { LONGLONG t0 = 0, e0 = 0; for (int j = 0; j < a.n; j++) if (a.l[j].pid == b.l[i].pid && a.l[j].cree == b.l[i].cree) { t0 = a.l[j].temps; e0 = a.l[j].ecrits; break; } b.l[i].temps -= t0; b.l[i].ecrits -= e0; }
  qsort(b.l, b.n, sizeof(LIGNE), parTemps);
  dire(L"Qui a travaillé pendant ces %.0f s :", dt); for (int i = 0; i < 18 && i < b.n && b.l[i].temps > 100000; i++) if (b.l[i].pid != moi) dire(L"  %7.0f ms  %7.1f Mo écrits  %ls %ls", b.l[i].temps / 1e4, b.l[i].ecrits / 1048576.0, b.l[i].nom, b.l[i].services);
  qsort(b.l, b.n, sizeof(LIGNE), parPrive); double somme = 0; for (int i = 0; i < b.n; i++) somme += b.l[i].prive / 1048576.0;
  dire(L"Mémoire privée des %d programmes : %.0f Mo", b.n - 1, somme); for (int i = 0; i < b.n; i++) if (b.l[i].pid != moi) dire(L"  %6.1f Mo  %5.1f Mo présents  %ls %ls", b.l[i].prive / 1048576.0, b.l[i].ws / 1048576.0, b.l[i].nom, b.l[i].services);

  // 2. Régularité : un réveil toutes les millisecondes pendant 30 s, en priorité haute comme un jeu
  timeBeginPeriod(1); SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS); int N = 30000; double *r = malloc(sizeof(double) * N); int nr = 0; double fin = maintenant() + 30;
  while (maintenant() < fin && nr < N) { double x = maintenant(); Sleep(1); r[nr++] = (maintenant() - x) * 1000; }
  qsort(r, nr, sizeof(double), cmpd); dire(L"REVEIL;%ls;n=%d;median=%.3f;p99=%.3f;p999=%.3f;pire=%.2f", nom, nr, r[nr / 2], r[nr * 99 / 100], r[nr * 999 / 1000], r[nr - 1]);
  // Images à 240 par seconde pendant 40 s : 2,5 ms de calcul chacune, on regarde les images en retard
  double q0 = maintenant(); puits += calcul(4000000); double par = (maintenant() - q0) / 4000000; for (int i = 0; i < 6; i++) { q0 = maintenant(); puits += calcul(4000000); double v = (maintenant() - q0) / 4000000; if (v < par) par = v; }
  int charge = (int)(.0025 / par), ni = 0, retard = 0; double pasI = 1 / 240.0, prochain = maintenant() + pasI, der = maintenant(); fin = maintenant() + 40;
  while (maintenant() < fin && ni < N) { puits += calcul(charge); double x = maintenant(); if (x > prochain) retard++; while (maintenant() < prochain) { if (prochain - maintenant() > .0018) Sleep(1); else YieldProcessor(); } x = maintenant(); r[ni++] = (x - der) * 1000; der = x; prochain += pasI; if (prochain < x) prochain = x + pasI; }
  qsort(r, ni, sizeof(double), cmpd); dire(L"IMAGES;%ls;n=%d;retard=%d;median=%.3f;p99=%.3f;p999=%.3f;pire=%.2f", nom, ni, retard, r[ni / 2], r[ni * 99 / 100], r[ni * 999 / 1000], r[ni - 1]);
  // 3. Force brute : même calcul sur un cœur, puis sur tous
  double un[7], tous[7]; for (int i = 0; i < 7; i++) { q0 = maintenant(); puits += calcul(60000000); un[i] = (maintenant() - q0) * 1000; HANDLE h[64]; TRAVAIL w[64]; q0 = maintenant(); for (int j = 0; j < c && j < 64; j++) { w[j].n = 60000000; h[j] = CreateThread(NULL, 0, bosser, &w[j], 0, NULL); } WaitForMultipleObjects(c < 64 ? c : 64, h, TRUE, INFINITE); tous[i] = (maintenant() - q0) * 1000; for (int j = 0; j < c && j < 64; j++) CloseHandle(h[j]); }
  qsort(un, 7, sizeof(double), cmpd); qsort(tous, 7, sizeof(double), cmpd); dire(L"CALCUL;%ls;unCoeurMs=%.1f;tousMs=%.1f", nom, un[3], tous[3]);
  timeEndPeriod(1); return 0;
}
