// Faux jeu en Direct3D 11 pour l'essai de la mesure : une fenêtre, des images présentées à un rythme connu, avec une image lente de temps en temps.
//   fauxjeu3d.exe <images par seconde> <secondes> [une image lente toutes les N images]
#define _WIN32_WINNT 0x0A00
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <timeapi.h>
#include <d3d11.h>
#include <dxgi1_4.h>
#include <stdio.h>
#include <stdlib.h>
static double maintenant(void) { static LARGE_INTEGER f; LARGE_INTEGER t; if (!f.QuadPart) QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return (double)t.QuadPart / f.QuadPart; }
int wmain(int argc, wchar_t **argv) {
  double ips = argc > 1 ? _wtof(argv[1]) : 120, duree = argc > 2 ? _wtof(argv[2]) : 20; int lente = argc > 3 ? _wtoi(argv[3]) : 0;
  WNDCLASSW c = { .lpfnWndProc = DefWindowProcW, .hInstance = GetModuleHandleW(NULL), .lpszClassName = L"FAUXJEU3D" }; RegisterClassW(&c);
  HWND w = CreateWindowExW(0, c.lpszClassName, L"Faux jeu 3D", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 60, 60, 800, 480, NULL, NULL, c.hInstance, NULL); keybd_event(0, 0, 0, 0); SetForegroundWindow(w);
  DXGI_SWAP_CHAIN_DESC d = { .BufferDesc = { .Format = DXGI_FORMAT_R8G8B8A8_UNORM }, .SampleDesc = { 1, 0 }, .BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT, .BufferCount = 1, .OutputWindow = w, .Windowed = TRUE, .SwapEffect = DXGI_SWAP_EFFECT_DISCARD }   /* copie : ce mode n'attend jamais l'écran, le rythme est donc exactement celui demandé */;
  ID3D11Device *dev; ID3D11DeviceContext *ctx; IDXGISwapChain *sc; HRESULT h = E_FAIL; D3D_DRIVER_TYPE t[] = { D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP };
  for (int i = 0; i < 2 && FAILED(h); i++)
    h = D3D11CreateDeviceAndSwapChain(NULL, t[i], NULL, 0, NULL, 0, D3D11_SDK_VERSION, &d, &sc, &dev, NULL, &ctx);
  if (FAILED(h)) { printf("pas de Direct3D : %08lx\n", h); return 2; }
  timeBeginPeriod(1); double pas = 1 / ips, t0 = maintenant(), prochain = t0; int n = 0;
  while (maintenant() < t0 + duree) { MSG m; while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
    ID3D11Texture2D *b; IDXGISwapChain_GetBuffer(sc, 0, &IID_ID3D11Texture2D, (void **)&b); ID3D11RenderTargetView *v; ID3D11Device_CreateRenderTargetView(dev, (ID3D11Resource *)b, NULL, &v); float k[4] = { (n % 120) / 120.f, .1f, .3f, 1 }; ID3D11DeviceContext_ClearRenderTargetView(ctx, v, k); ID3D11RenderTargetView_Release(v); ID3D11Texture2D_Release(b);
    prochain += lente && n % lente == lente - 1 ? pas * 4 : pas; while (maintenant() < prochain) { if (prochain - maintenant() > .0018) Sleep(1); } IDXGISwapChain_Present(sc, 0, 0); n++; }
  printf("images=%d parSeconde=%.1f\n", n, n / (maintenant() - t0)); return 0;
}
