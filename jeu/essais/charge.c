// Programme de fond pour l'essai : occupe des cœurs et de la mémoire, et note son dossier et ses options pour vérifier qu'on le relance à l'identique.
//   charge.exe <cœurs occupés> <Mo de mémoire> [fichier à compléter dans le dossier de travail]
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static volatile double puits;
static DWORD WINAPI brule(void *p) { (void)p; for (double x = 1;;) { x = x * 1.0000001 + 1e-9; puits = x; } return 0; }
int wmain(int argc, wchar_t **argv) {
  int n = argc > 1 ? _wtoi(argv[1]) : 1, mo = argc > 2 ? _wtoi(argv[2]) : 0; if (mo) { char *m = malloc((size_t)mo << 20); memset(m, 1, (size_t)mo << 20); }
  if (argc > 3) { wchar_t d[MAX_PATH]; GetCurrentDirectoryW(MAX_PATH, d); FILE *f = _wfopen(argv[3], L"a"); if (f) { fprintf(f, "%ls|%ls\n", d, GetCommandLineW()); fclose(f); } }
  for (int i = 0; i < n; i++) CloseHandle(CreateThread(NULL, 0, brule, NULL, 0, NULL)); Sleep(INFINITE); return 0;
}
