/* Compile les programmes des scènes avec d3dcompiler_47 : compiler.exe <dossier scenes> */
#include <windows.h>
#include <d3dcompiler.h>
#include <stdio.h>
#include <wchar.h>
typedef HRESULT (WINAPI *F)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO *, ID3DInclude *, LPCSTR, LPCSTR, UINT, UINT, ID3DBlob **, ID3DBlob **);
typedef HRESULT (WINAPI *G)(LPCVOID, SIZE_T, UINT, LPCSTR, ID3DBlob **);
int wmain(int n, wchar_t **a) {
    static const struct { const wchar_t *f, *s; const char *c; } L[] = { { L"image.hlsl", L"image.cso", "ps_5_0" }, { L"grains_vs.hlsl", L"grains_vs.cso", "vs_5_0" }, { L"grains_ps.hlsl", L"grains_ps.cso", "ps_5_0" } };
    HMODULE m = LoadLibraryW(L"d3dcompiler_47.dll"); F f = (F)(void *)GetProcAddress(m, "D3DCompile"); G g = (G)(void *)GetProcAddress(m, "D3DDisassemble"); WIN32_FIND_DATAW d; wchar_t p[520]; HANDLE h; int ok = 0, ko = 0, i;
    if (n < 2 || !f) return 1;
    swprintf(p, 520, L"%ls\\*", a[1]); h = FindFirstFileW(p, &d);
    do { if (d.cFileName[0] == L'.') continue;
        for (i = 0; i < 3; i++) { FILE *q; char *t; long k; ID3DBlob *b = NULL, *e = NULL, *s = NULL; HRESULT r; swprintf(p, 520, L"%ls\\%ls\\%ls", a[1], d.cFileName, L[i].f); if (!(q = _wfopen(p, L"rb"))) continue; fseek(q, 0, SEEK_END); k = ftell(q); rewind(q); t = malloc(k); fread(t, 1, k, q); fclose(q);
            r = f(t, k, NULL, NULL, NULL, "main", L[i].c, D3DCOMPILE_OPTIMIZATION_LEVEL3 | D3DCOMPILE_ENABLE_STRICTNESS, 0, &b, &e);
            if (e) printf("%ls/%ls %08lx %s\n", d.cFileName, L[i].f, r, (char *)e->lpVtbl->GetBufferPointer(e));
            if (SUCCEEDED(r)) { char *u = NULL; ok++; swprintf(p, 520, L"%ls\\%ls\\%ls", a[1], d.cFileName, L[i].s); q = _wfopen(p, L"wb"); fwrite(b->lpVtbl->GetBufferPointer(b), 1, b->lpVtbl->GetBufferSize(b), q); fclose(q); if (g && SUCCEEDED(g(b->lpVtbl->GetBufferPointer(b), b->lpVtbl->GetBufferSize(b), 0, NULL, &s))) u = strstr((char *)s->lpVtbl->GetBufferPointer(s), "// Approximately"); printf("%-10ls %-15ls %5lu octets  %.44s\n", d.cFileName, L[i].s, (unsigned long)b->lpVtbl->GetBufferSize(b), u ? u + 17 : ""); } else ko++;
        }
    } while (FindNextFileW(h, &d)); printf("%d compiles, %d en echec\n", ok, ko); return ko; }
