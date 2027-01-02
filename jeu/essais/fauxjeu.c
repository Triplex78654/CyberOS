// Faux jeu pour l'essai du mode jeu : une fenêtre, et 240 images par seconde calculées sur tous les cœurs, comme un vrai moteur.
//   fauxjeu.exe <nom> <secondes> <fichier>
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <timeapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
static volatile double puits; static volatile LONG reste; static HANDLE depart[64], fini; static int charge, arret;
static double maintenant(void) { static LARGE_INTEGER f; LARGE_INTEGER t; if (!f.QuadPart) QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return (double)t.QuadPart / f.QuadPart; }
static double calcul(int n) { double x = 1.000001, s = 0; for (int i = 0; i < n; i++) { s += sqrt(x * i + 1.0); x = x * 1.0000001 + 1e-9; } return s; }
static DWORD WINAPI ouvrier(void *p) { int i = (int)(INT_PTR)p; for (;;) { WaitForSingleObject(depart[i], INFINITE); if (arret) return 0; puits += calcul(charge); if (!InterlockedDecrement(&reste)) SetEvent(fini); } }
static int cmpd(const void *a, const void *b) { double x = *(double *)a, y = *(double *)b; return x < y ? -1 : x > y; }
int WINAPI wWinMain(HINSTANCE ici, HINSTANCE av, PWSTR ligne, int vue) { (void)ici; (void)av; (void)ligne; (void)vue; int argc = __argc; wchar_t **argv = __wargv;
  double duree = argc > 2 ? _wtof(argv[2]) : 10; WNDCLASSW c = { .lpfnWndProc = DefWindowProcW, .hInstance = GetModuleHandleW(NULL), .lpszClassName = L"FAUXJEU", .hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH) }; RegisterClassW(&c);
  HWND w = CreateWindowExW(0, L"FAUXJEU", L"Faux jeu", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 40, 40, 900, 560, NULL, NULL, c.hInstance, NULL); keybd_event(0, 0, 0, 0); SetForegroundWindow(w);
  SYSTEM_INFO s; GetSystemInfo(&s); int n = s.dwNumberOfProcessors; if (n > 64) n = 64; double par = 1; for (int i = 0; i < 9; i++) { double a = maintenant(); puits += calcul(2000000); double v = (maintenant() - a) / 2000000; if (v < par) par = v; }
  charge = (int)(.0020 / par); fini = CreateEventW(NULL, FALSE, FALSE, NULL); for (int i = 1; i < n; i++) { depart[i] = CreateEventW(NULL, FALSE, FALSE, NULL); CloseHandle(CreateThread(NULL, 0, ouvrier, (void *)(INT_PTR)i, 0, NULL)); }
  timeBeginPeriod(1); int N = (int)(duree * 1000) + 1000, k = 0, tard = 0; double *r = malloc(N * sizeof *r), pas = 1 / 240.0, t0 = maintenant() + 1, der = 0, prochain = t0; 
  for (MSG m;;) { while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { if (m.message == WM_APP) { ShowWindow(w, SW_MINIMIZE); ShowWindow(w, SW_RESTORE); SetForegroundWindow(w); } if (m.message == WM_APP + 1) ShowWindow(w, SW_MINIMIZE); DispatchMessageW(&m); } double x = maintenant(); if (x > t0 + duree || k >= N) break;
    reste = n; for (int i = 1; i < n; i++) SetEvent(depart[i]); puits += calcul(charge); if (InterlockedDecrement(&reste)) WaitForSingleObject(fini, INFINITE); else ResetEvent(fini);
    x = maintenant(); if (x > prochain) tard++; while (maintenant() < prochain) { if (prochain - maintenant() > .0018) Sleep(1); else YieldProcessor(); }
    x = maintenant(); if (der && x > t0) r[k++] = (x - der) * 1000; else tard = 0; der = x; prochain += pas; if (prochain < x) prochain = x + pas; }
  qsort(r, k, sizeof *r, cmpd); double tot = 0; for (int i = 0; i < k; i++) tot += r[i]; FILE *f = argc > 3 ? _wfopen(argv[3], L"a") : stdout; double pire = 0; int un = k / 100; for (int i = 0; i < un; i++) pire += r[k - 1 - i];
  fprintf(f, "%ls;images=%d;parSeconde=%.1f;unPourcent=%.1f;tard=%.2f;median=%.2f;p99=%.2f;p999=%.2f;pire=%.1f\n", argc > 1 ? argv[1] : L"essai", k, k / tot * 1000, un ? 1000 / (pire / un) : 0, 100.0 * tard / k, r[k / 2], r[k * 99 / 100], r[k * 999 / 1000], r[k - 1]); fclose(f); return 0;
}
