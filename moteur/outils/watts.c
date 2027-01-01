/* CYBEROS, watts : lit la puissance que donne le pilote AMD, quatre fois par seconde, sans rien régler.
   watts.exe 12      moyenne sur 12 secondes : watts, puis fréquences de la puce et de sa mémoire en MHz
   Les numéros des capteurs viennent de l'ADL, la bibliothèque publique d'AMD : https://gpuopen.com/adl/ */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct { int present, valeur; } Capteur;
typedef struct { int taille; Capteur c[256]; } Releve;
typedef void *(__stdcall *Memoire)(int);
typedef int (*Creer)(Memoire, int, void **);
typedef int (*Nombre)(void *, int *);
typedef int (*Lire)(void *, int, Releve *);
typedef int (*Fermer)(void *);
enum { PUCE_MHZ = 1, MEMOIRE_MHZ = 2, WATTS = 23 };
static void *__stdcall memoire(int n) { return malloc((size_t)n); }

int main(int n, char **a) {
    int secondes = n > 1 ? atoi(a[1]) : 10, nb = 0, i, carte = -1, k; double s[3] = { 0 }; void *x = NULL; static Releve r;
    HMODULE d = LoadLibraryExW(L"atiadlxx.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    Creer creer = d ? (Creer)(void *)GetProcAddress(d, "ADL2_Main_Control_Create") : NULL; Nombre nombre = d ? (Nombre)(void *)GetProcAddress(d, "ADL2_Adapter_NumberOfAdapters_Get") : NULL;
    Lire lire = d ? (Lire)(void *)GetProcAddress(d, "ADL2_New_QueryPMLogData_Get") : NULL; Fermer fermer = d ? (Fermer)(void *)GetProcAddress(d, "ADL2_Main_Control_Destroy") : NULL;
    if (!creer || !nombre || !lire || creer(memoire, 1, &x) || nombre(x, &nb)) { puts("{\"erreur\":\"pas de pilote AMD\"}"); return 1; }
    for (i = 0; i < nb && carte < 0; i++) { memset(&r, 0, sizeof r); r.taille = sizeof r; if (!lire(x, i, &r) && r.c[WATTS].present) carte = i; }
    if (carte < 0) { puts("{\"erreur\":\"cette carte ne donne pas sa puissance\"}"); if (fermer) fermer(x); return 2; }
    if (secondes < 1) secondes = 1;
    for (k = 0; k < secondes * 4; k++) { Sleep(250); memset(&r, 0, sizeof r); r.taille = sizeof r; if (lire(x, carte, &r)) break; s[0] += r.c[WATTS].valeur; s[1] += r.c[PUCE_MHZ].valeur; s[2] += r.c[MEMOIRE_MHZ].valeur; }
    if (k) printf("{\"watts\":%.2f,\"puceMHz\":%.0f,\"memoireMHz\":%.0f,\"mesures\":%d}\n", s[0] / k, s[1] / k, s[2] / k, k);
    if (fermer) fermer(x);
    return k ? 0 : 3;
}
