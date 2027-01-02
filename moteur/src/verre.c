/* Le verre : une petite copie floue de chaque écran, partagée par la barre et tous les gadgets, et la plaque qui la montre.
   La copie fait un quart de l'écran, elle est refaite dix fois par seconde au plus : son prix ne dépend pas du nombre de gadgets. */
#include "barre_gpu.h"
typedef struct { ID3D11Texture2D *t; ID3D11RenderTargetView *r; ID3D11ShaderResourceView *v; int l, h; } Toile;
typedef struct { Toile petit, t1, f1, t2, f2; double der; int pret; float u, k, l, h; } Lumiere;      /* u : points de l'écran par unité ; k : points de l'image du fond par unité ; l, h : taille de l'écran en unités */
static Lumiere lumieres[MAX_ECRANS];
static ID3D11PixelShader *ps_reduire, *ps_flou, *ps_verre, *ps_calque; static ID3D11Buffer *cb_passe, *cb_verre; static int taille_interface = 100;

static void fermer_toile(Toile *t) { LIBERER(t->v); LIBERER(t->r); LIBERER(t->t); t->l = t->h = 0; }
static int ouvrir_toile(Toile *t, int l, int h) {
    D3D11_TEXTURE2D_DESC d; l = max(1, l); h = max(1, h); if (t->t && t->l == l && t->h == h) return 1;
    fermer_toile(t); memset(&d, 0, sizeof d); d.Width = l; d.Height = h; d.MipLevels = d.ArraySize = 1; d.Format = DXGI_FORMAT_R11G11B10_FLOAT; d.SampleDesc.Count = 1; d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(ID3D11Device_CreateTexture2D(app, &d, NULL, &t->t)) || FAILED(ID3D11Device_CreateRenderTargetView(app, (ID3D11Resource *)t->t, NULL, &t->r)) || FAILED(ID3D11Device_CreateShaderResourceView(app, (ID3D11Resource *)t->t, NULL, &t->v))) { fermer_toile(t); return 0; }
    t->l = l; t->h = h; return 1;
}
static void fermer_lumieres(void) { int i; for (i = 0; i < MAX_ECRANS; i++) { Lumiere *u = &lumieres[i]; fermer_toile(&u->petit); fermer_toile(&u->t1); fermer_toile(&u->f1); fermer_toile(&u->t2); fermer_toile(&u->f2); u->pret = 0; } }
static void fermer_verre(void) { fermer_lumieres(); LIBERER(ps_reduire); LIBERER(ps_flou); LIBERER(ps_verre); LIBERER(ps_calque); LIBERER(cb_passe); LIBERER(cb_verre); }
static int ouvrir_verre(void) {
    D3D11_BUFFER_DESC c = { 32, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0 }; HRESULT hr; if (ps_verre) return 1;
    hr = ID3D11Device_CreatePixelShader(app, REDUIRE, sizeof REDUIRE, NULL, &ps_reduire);
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreatePixelShader(app, FLOU, sizeof FLOU, NULL, &ps_flou);
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreatePixelShader(app, CALQUE, sizeof CALQUE, NULL, &ps_calque);
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateBuffer(app, &c, NULL, &cb_passe);
    c.ByteWidth = 80;
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateBuffer(app, &c, NULL, &cb_verre);
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreatePixelShader(app, VERRE, sizeof VERRE, NULL, &ps_verre);
    if (FAILED(hr)) { journal(L"Verre : carte graphique inutilisable (%08lx)", hr); fermer_verre(); return 0; }
    return 1;
}
/* taille de l'interface : celle choisie dans Windows pour cet écran, un peu plus grande sur un grand écran, et le réglage « taille » en plus */
static void mesurer_ecran(Ecran *e) {
    typedef HRESULT (WINAPI *F)(HMONITOR, int, UINT *, UINT *); static F lu; static int cherche; Lumiere *u = &lumieres[e - ecrans]; float w = (float)(e->r.right - e->r.left), h = (float)(e->r.bottom - e->r.top), d = 1; UINT x = 96, y = 96;
    if (!cherche) { HMODULE m = LoadLibraryExW(L"shcore.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32); cherche = 1; if (m) lu = (F)(void *)GetProcAddress(m, "GetDpiForMonitor"); }
    if (lu && SUCCEEDED(lu(mode_fenetre ? MonitorFromWindow(fen_essai, MONITOR_DEFAULTTONEAREST) : MonitorFromRect(&e->r, MONITOR_DEFAULTTONEAREST), 0, &x, &y))) d = x / 96.f;
    u->u = d * max(1, min(1.25f, h / d / 960)) * taille_interface / 100; u->l = w / u->u; u->h = h / u->u; u->k = e->l / u->l;
}
static void etat(ID3D11RenderTargetView *cible, float x, float y, float l, float h, ID3D11PixelShader *ps, ID3D11Buffer **c, int mele) {
    D3D11_VIEWPORT v = { x, y, l, h, 0, 1 }; static const float nul[4]; ID3D11DeviceContext_OMSetRenderTargets(ctx, 1, &cible, NULL); ID3D11DeviceContext_RSSetViewports(ctx, 1, &v); ID3D11DeviceContext_RSSetState(ctx, trame); ID3D11DeviceContext_OMSetBlendState(ctx, mele ? melange : NULL, nul, 0xffffffff);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST); ID3D11DeviceContext_VSSetShader(ctx, vs_plein, NULL, 0); ID3D11DeviceContext_PSSetShader(ctx, ps, NULL, 0); ID3D11DeviceContext_PSSetSamplers(ctx, 0, 1, &lissage); ID3D11DeviceContext_PSSetConstantBuffers(ctx, 0, 1, c);
}
static void oublier_textures(void) { ID3D11ShaderResourceView *r[2] = { NULL, NULL }; ID3D11DeviceContext_PSSetShaderResources(ctx, 0, 2, r); }
static void passe(ID3D11PixelShader *ps, ID3D11ShaderResourceView *s, Toile *t, float dx, float dy, float large) {
    float c[8] = { dx / t->l, dy / t->h, large, 0, 1.f / t->l, 1.f / t->h, 0, 0 }; oublier_textures(); etat(t->r, 0, 0, (float)t->l, (float)t->h, ps, &cb_passe, 0);
    ID3D11DeviceContext_UpdateSubresource(ctx, (ID3D11Resource *)cb_passe, 0, NULL, c, 0, 0); ID3D11DeviceContext_PSSetShaderResources(ctx, 0, 1, &s); ID3D11DeviceContext_Draw(ctx, 3, 0);
}
/* juste après le dessin du fond : la lumière que le verre va montrer. Rend 1 si elle a changé */
static int eclairer(Ecran *e, double t, int force) {
    Lumiere *u = &lumieres[e - ecrans]; int l = (int)ceilf(u->l / 4), h = (int)ceilf(u->h / 4);
    if (!e->vue || (u->pret && !force && (t - u->der < .095 || (e->scene && e->scene->genre == 3)))) return 0;      /* une image fixe ne change pas */
    if (!ouvrir_toile(&u->petit, l, h) || !ouvrir_toile(&u->t1, l, h) || !ouvrir_toile(&u->f1, l, h) || !ouvrir_toile(&u->t2, l / 2, h / 2) || !ouvrir_toile(&u->f2, l / 2, h / 2)) return 0;
    passe(ps_reduire, e->vue, &u->petit, 0, 0, 1); passe(ps_flou, u->petit.v, &u->t1, 1, 0, 1.3f); passe(ps_flou, u->t1.v, &u->f1, 0, 1, 1.3f); passe(ps_flou, u->f1.v, &u->t2, 2, 0, 2.6f); passe(ps_flou, u->t2.v, &u->f2, 0, 2, 2.6f);
    oublier_textures(); u->pret = 1; u->der = t; return 1;
}
typedef struct { float l, h, r, opacite, ombre, haut, bas, plafond, eclat; } Plaque;      /* taille et matière d'une plaque */
/* pose une plaque de verre. ox, oy : sa place dans l'image, en points ; x, y : sa place sur l'écran, en unités */
static void poser_plaque(const Lumiere *u, const Plaque *p, ID3D11RenderTargetView *cible, float k, float ox, float oy, float x, float y) {
    const float M = 36; float c[20] = { p->l, p->h, p->r, k, u->l, u->h, x, y, ox, oy, p->opacite, p->ombre, p->haut, p->bas, p->plafond, p->eclat, .0034f, .0040f, .0075f, 1.35f }; ID3D11ShaderResourceView *v[2] = { u->f1.v, u->f2.v };
    if (!u->pret || p->opacite <= 0) return;
    etat(cible, floorf(ox - M * k), floorf(oy - M * k), ceilf((p->l + 2 * M) * k) + 1, ceilf((p->h + 2 * M) * k) + 1, ps_verre, &cb_verre, 1); ID3D11DeviceContext_UpdateSubresource(ctx, (ID3D11Resource *)cb_verre, 0, NULL, c, 0, 0); ID3D11DeviceContext_PSSetShaderResources(ctx, 0, 2, v); ID3D11DeviceContext_Draw(ctx, 3, 0); oublier_textures();
}
static void poser_feuille(const Feuille *f, ID3D11RenderTargetView *cible, float ox, float oy, float opacite) {
    float c[8] = { ox, oy, opacite, 0 }; if (!f->v) return;
    etat(cible, ox, oy, (float)f->l, (float)f->h, ps_calque, &cb_passe, 1); ID3D11DeviceContext_UpdateSubresource(ctx, (ID3D11Resource *)cb_passe, 0, NULL, c, 0, 0); ID3D11DeviceContext_PSSetShaderResources(ctx, 0, 1, &f->v); ID3D11DeviceContext_Draw(ctx, 3, 0); oublier_textures();
}
