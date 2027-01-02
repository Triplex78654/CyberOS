/* L'encre de l'interface : textes, heure en points lumineux, icônes et petits dessins, posés sur le verre.
   Direct2D et DirectWrite font le travail. Ils ne sont chargés que si la barre ou un gadget est affiché.
   Chaque plaque garde sa feuille déjà dessinée : on ne redessine que ce qui change. Mesures en unités d'écran (96 par pouce). */
#include <d2d1_1.h>
#include <dwrite_3.h>
#include "traits.h"

enum { GAUCHE, CENTRE, DROITE };
typedef struct { ID3D11Texture2D *t; ID3D11ShaderResourceView *v; ID2D1Bitmap1 *b; int l, h; } Feuille;
static ID2D1Factory1 *d2f; static ID2D1DeviceContext *dc; static ID2D1SolidColorBrush *plume; static IDWriteFactory3 *dwf; static IDWriteFontCollection1 *police;
static ID2D1PathGeometry *geos[NB_TRAITS]; static struct { float t; int g, p; IDWriteTextFormat *f; } styles[48]; static int nb_styles;
static D2D1_MATRIX_3X2_F base;                     /* l'échelle de la feuille ouverte */
#define POLICE L"Host Grotesk"
#define CIBLE ((ID2D1RenderTarget *)dc)

static void fermer_encre(void) {
    int i; for (i = 0; i < NB_TRAITS; i++) LIBERER(geos[i]);
    for (i = 0; i < nb_styles; i++) LIBERER(styles[i].f);
    nb_styles = 0; LIBERER(police); LIBERER(plume); LIBERER(dc); LIBERER(d2f); LIBERER(dwf);
}
static void charger_police(void) {                 /* la police livrée avec le programme ; rien n'est installé dans Windows */
    static const wchar_t *const F[] = { L"Regular", L"Medium", L"SemiBold", L"Bold" }; IDWriteFontSetBuilder *b = NULL; IDWriteFontSet *s = NULL; wchar_t ch[MAX_PATH]; int i, n = 0;
    if (FAILED(IDWriteFactory3_CreateFontSetBuilder(dwf, &b))) return;
    for (i = 0; i < 4; i++) { IDWriteFontFaceReference *r = NULL; chemin(ch, L"%ls\\polices\\HostGrotesk-%ls.ttf", dossier, F[i]); if (SUCCEEDED(IDWriteFactory3_CreateFontFaceReference(dwf, ch, NULL, 0, DWRITE_FONT_SIMULATIONS_NONE, &r)) && SUCCEEDED(IDWriteFontSetBuilder_AddFontFaceReference(b, r))) n++; LIBERER(r); }
    if (n && SUCCEEDED(IDWriteFontSetBuilder_CreateFontSet(b, &s)) && FAILED(IDWriteFactory3_CreateFontCollectionFromFontSet(dwf, s, &police))) police = NULL;
    LIBERER(s); LIBERER(b); if (!police) journal(L"Police de l'interface introuvable : celle de Windows la remplace");
}
static int ouvrir_encre(void) {
    typedef HRESULT (WINAPI *F2)(D2D1_FACTORY_TYPE, REFIID, const D2D1_FACTORY_OPTIONS *, void **); typedef HRESULT (WINAPI *FW)(DWRITE_FACTORY_TYPE, REFIID, IUnknown **);
    static const IID F1 = { 0xbb12d362, 0xdaee, 0x4b9a, { 0xaa, 0x1d, 0x14, 0xba, 0x40, 0x1c, 0xfa, 0x1f } }, W3 = { 0x9a1b41c3, 0xd3bb, 0x466a, { 0x87, 0xfc, 0xfe, 0x67, 0x55, 0x6a, 0x3b, 0x65 } };
    static const D2D1_COLOR_F blanc = { 1, 1, 1, 1 }; HMODULE m, w; F2 f2; FW fw; IDXGIDevice *x = NULL; ID2D1Device *d = NULL; HRESULT hr = E_FAIL;
    if (dc) return 1;
    m = LoadLibraryExW(L"d2d1.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32); w = LoadLibraryExW(L"dwrite.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32); if (!m || !w) return 0;
    f2 = (F2)(void *)GetProcAddress(m, "D2D1CreateFactory"); fw = (FW)(void *)GetProcAddress(w, "DWriteCreateFactory"); if (!f2 || !fw) return 0;
    if (SUCCEEDED(hr = f2(D2D1_FACTORY_TYPE_SINGLE_THREADED, &F1, NULL, (void **)&d2f)) && SUCCEEDED(hr = ID3D11Device_QueryInterface(app, &IID_IDXGIDevice, (void **)&x)) && SUCCEEDED(hr = ID2D1Factory1_CreateDevice(d2f, x, &d)) &&
        SUCCEEDED(hr = ID2D1Device_CreateDeviceContext(d, D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &dc)) && SUCCEEDED(hr = fw(DWRITE_FACTORY_TYPE_ISOLATED, &W3, (IUnknown **)&dwf))) { ID2D1Device_SetMaximumTextureMemory(d, 6 << 20); hr = ID2D1RenderTarget_CreateSolidColorBrush(CIBLE, &blanc, NULL, &plume); }
    LIBERER(d); LIBERER(x); if (FAILED(hr)) { journal(L"Textes de l'interface impossibles (%08lx)", hr); fermer_encre(); return 0; }
    ID2D1RenderTarget_SetTextAntialiasMode(CIBLE, D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE); charger_police(); return 1;
}

/* ---------- les feuilles ---------- */
static void fermer_feuille(Feuille *f) { LIBERER(f->b); LIBERER(f->v); LIBERER(f->t); f->l = f->h = 0; }
static int ouvrir_feuille(Feuille *f, int l, int h) {
    D3D11_TEXTURE2D_DESC d; D2D1_BITMAP_PROPERTIES1 p; IDXGISurface *s = NULL; HRESULT hr; l = max(1, l); h = max(1, h);
    if (f->t && f->l == l && f->h == h) return 1;
    fermer_feuille(f); memset(&d, 0, sizeof d); d.Width = l; d.Height = h; d.MipLevels = d.ArraySize = 1; d.Format = DXGI_FORMAT_B8G8R8A8_UNORM; d.SampleDesc.Count = 1; d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    memset(&p, 0, sizeof p); p.pixelFormat.format = DXGI_FORMAT_B8G8R8A8_UNORM; p.pixelFormat.alphaMode = D2D1_ALPHA_MODE_PREMULTIPLIED; p.dpiX = p.dpiY = 96; p.bitmapOptions = D2D1_BITMAP_OPTIONS_TARGET;
    if (SUCCEEDED(hr = ID3D11Device_CreateTexture2D(app, &d, NULL, &f->t)) && SUCCEEDED(hr = ID3D11Device_CreateShaderResourceView(app, (ID3D11Resource *)f->t, NULL, &f->v)) && SUCCEEDED(hr = ID3D11Texture2D_QueryInterface(f->t, &IID_IDXGISurface, (void **)&s))) hr = dc->lpVtbl->CreateBitmapFromDxgiSurface(dc, s, &p, &f->b);
    LIBERER(s); if (FAILED(hr)) { journal(L"Feuille de %d x %d refusée (%08lx)", l, h, hr); fermer_feuille(f); return 0; }
    f->l = l; f->h = h; return 1;
}
static void echelle(float k, float x, float y) { base._11 = base._22 = k; base._12 = base._21 = 0; base._31 = x; base._32 = y; ID2D1RenderTarget_SetTransform(CIBLE, &base); }
static void debuter(Feuille *f, float k, float x, float y) { static const D2D1_COLOR_F rien; dc->lpVtbl->SetTarget(dc, (ID2D1Image *)f->b); ID2D1RenderTarget_BeginDraw(CIBLE); echelle(1, 0, 0); ID2D1RenderTarget_Clear(CIBLE, &rien); echelle(k, x, y); }
static int finir(void) { HRESULT hr = ID2D1RenderTarget_EndDraw(CIBLE, NULL, NULL); dc->lpVtbl->SetTarget(dc, NULL); return SUCCEEDED(hr); }

/* ---------- le pinceau ---------- */
static void encrer(unsigned rgb, float a) { D2D1_COLOR_F c; c.r = (rgb >> 16 & 255) / 255.f; c.g = (rgb >> 8 & 255) / 255.f; c.b = (rgb & 255) / 255.f; c.a = a; ID2D1SolidColorBrush_SetColor(plume, &c); }
static IDWriteTextFormat *style(float t, int g, int p) {
    static const DWRITE_TEXT_ALIGNMENT A[] = { DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_TEXT_ALIGNMENT_TRAILING }; static const DWRITE_TRIMMING coupe = { DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 }; IDWriteTextFormat *f = NULL; IDWriteInlineObject *o = NULL; int i;
    for (i = 0; i < nb_styles; i++) if (styles[i].t == t && styles[i].g == g && styles[i].p == p) return styles[i].f;
    if (nb_styles == 48 || FAILED(IDWriteFactory_CreateTextFormat((IDWriteFactory *)dwf, police ? POLICE : L"Segoe UI Variable Text", (IDWriteFontCollection *)police, (DWRITE_FONT_WEIGHT)g, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, t, L"fr-FR", &f))) return NULL;
    IDWriteTextFormat_SetTextAlignment(f, A[p]); IDWriteTextFormat_SetParagraphAlignment(f, DWRITE_PARAGRAPH_ALIGNMENT_CENTER); IDWriteTextFormat_SetWordWrapping(f, DWRITE_WORD_WRAPPING_NO_WRAP);
    if (SUCCEEDED(IDWriteFactory_CreateEllipsisTrimmingSign((IDWriteFactory *)dwf, f, &o))) { IDWriteTextFormat_SetTrimming(f, &coupe, o); LIBERER(o); }
    styles[nb_styles].t = t; styles[nb_styles].g = g; styles[nb_styles].p = p; styles[nb_styles].f = f; return styles[nb_styles++].f;
}
/* une ligne de texte, centrée en hauteur sur y ; trop longue, elle finit par trois points */
static void ecrire(const wchar_t *s, float x, float y, float l, float t, int g, int p) { D2D1_RECT_F r = { x, y - t, x + l, y + t }; IDWriteTextFormat *f = style(t, g, p); if (f && *s) ID2D1RenderTarget_DrawText(CIBLE, s, (UINT32)wcslen(s), f, &r, (ID2D1Brush *)plume, D2D1_DRAW_TEXT_OPTIONS_NONE, DWRITE_MEASURING_MODE_NATURAL); }
static float largeur(const wchar_t *s, float t, int g) { IDWriteTextLayout *y = NULL; DWRITE_TEXT_METRICS m; IDWriteTextFormat *f = style(t, g, GAUCHE); float l = 0; if (f && SUCCEEDED(IDWriteFactory_CreateTextLayout((IDWriteFactory *)dwf, s, (UINT32)wcslen(s), f, 4000, 100, &y))) { if (SUCCEEDED(IDWriteTextLayout_GetMetrics(y, &m))) l = m.widthIncludingTrailingWhitespace; LIBERER(y); } return l; }
/* un texte sur plusieurs lignes, qui commence en haut ; rend sa hauteur */
static float ecrire_bloc(const wchar_t *s, float x, float y, float l, float h, float t, int g, float interligne) {
    IDWriteTextLayout *a = NULL; DWRITE_TEXT_METRICS m; IDWriteTextFormat *f = style(t, g, GAUCHE); D2D1_POINT_2F o = { x, y }; float v = 0; if (!f || !*s || FAILED(IDWriteFactory_CreateTextLayout((IDWriteFactory *)dwf, s, (UINT32)wcslen(s), f, l, h, &a))) return 0;
    IDWriteTextLayout_SetWordWrapping(a, DWRITE_WORD_WRAPPING_WRAP); IDWriteTextLayout_SetParagraphAlignment(a, DWRITE_PARAGRAPH_ALIGNMENT_NEAR); IDWriteTextLayout_SetLineSpacing(a, DWRITE_LINE_SPACING_METHOD_UNIFORM, interligne, interligne * .74f);
    ID2D1RenderTarget_DrawTextLayout(CIBLE, o, a, (ID2D1Brush *)plume, D2D1_DRAW_TEXT_OPTIONS_CLIP); if (SUCCEEDED(IDWriteTextLayout_GetMetrics(a, &m))) v = m.height; LIBERER(a); return v;
}
static void pastille(float x, float y, float l, float h, float r) { D2D1_ROUNDED_RECT p = { { x, y, x + l, y + h }, r, r }; ID2D1RenderTarget_FillRoundedRectangle(CIBLE, &p, (ID2D1Brush *)plume); }
static void contour(float x, float y, float l, float h, float r, float e) { D2D1_ROUNDED_RECT p = { { x + e / 2, y + e / 2, x + l - e / 2, y + h - e / 2 }, r, r }; ID2D1RenderTarget_DrawRoundedRectangle(CIBLE, &p, (ID2D1Brush *)plume, e, NULL); }
static void rond(float x, float y, float r) { D2D1_ELLIPSE e = { { x, y }, r, r }; ID2D1RenderTarget_FillEllipse(CIBLE, &e, (ID2D1Brush *)plume); }
static void poser_image(ID2D1Bitmap1 *b, float x, float y, float l, float h, float a, int net) { D2D1_RECT_F r = { x, y, x + l, y + h }; if (b) dc->lpVtbl->DrawBitmap(dc, (ID2D1Bitmap *)b, &r, a, net ? D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR : D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC, NULL, NULL); }
/* une image aux coins ronds */
static void vignette(ID2D1Bitmap1 *b, int bl, int bh, float x, float y, float l, float h, float r) {
    D2D1_BITMAP_BRUSH_PROPERTIES1 p = { D2D1_EXTEND_MODE_CLAMP, D2D1_EXTEND_MODE_CLAMP, D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC }; D2D1_BRUSH_PROPERTIES q; ID2D1BitmapBrush1 *c = NULL; D2D1_ROUNDED_RECT z = { { x, y, x + l, y + h }, r, r }; float e;
    if (!b || !bl || !bh) return;
    e = max(l / bl, h / bh); q.opacity = 1; q.transform._11 = q.transform._22 = e; q.transform._12 = q.transform._21 = 0; q.transform._31 = x + (l - bl * e) / 2; q.transform._32 = y + (h - bh * e) / 2;
    if (SUCCEEDED(dc->lpVtbl->CreateBitmapBrush(dc, (ID2D1Bitmap *)b, &p, &q, &c))) { ID2D1RenderTarget_FillRoundedRectangle(CIBLE, &z, (ID2D1Brush *)c); LIBERER(c); }
}
static ID2D1Bitmap1 *bitmap(const void *pixels, int l, int h) { D2D1_BITMAP_PROPERTIES1 p; D2D1_SIZE_U t; ID2D1Bitmap1 *b = NULL; t.width = l; t.height = h; memset(&p, 0, sizeof p); p.pixelFormat.format = DXGI_FORMAT_B8G8R8A8_UNORM; p.pixelFormat.alphaMode = D2D1_ALPHA_MODE_PREMULTIPLIED; p.dpiX = p.dpiY = 96; return dc && SUCCEEDED(dc->lpVtbl->CreateBitmap(dc, t, pixels, l * 4, &p, &b)) ? b : NULL; }
/* un petit dessin de traits.h, centré sur (x, y) */
static void trait(int n, float x, float y, float t) {
    D2D1_MATRIX_3X2_F m = base; float e = t / 2560;
    if (!geos[n]) {
        ID2D1GeometrySink *s = NULL; const char *c = TRAITS[n]; char *f; int ouvert = 0; if (FAILED(ID2D1Factory_CreatePathGeometry((ID2D1Factory *)d2f, &geos[n]))) return;
        if (FAILED(geos[n]->lpVtbl->Open(geos[n], &s))) { LIBERER(geos[n]); return; }
        ID2D1GeometrySink_SetFillMode(s, D2D1_FILL_MODE_WINDING);
        while (*c) {
            char o = *c++; float v[6]; int i, k = o == 'C' ? 6 : o == 'Z' ? 0 : 2; for (i = 0; i < k; i++) { v[i] = strtof(c, &f); c = f; } while (*c == ' ') c++;
            if (o == 'M') { D2D1_POINT_2F p = { v[0], v[1] }; if (ouvert) ID2D1GeometrySink_EndFigure(s, D2D1_FIGURE_END_CLOSED); ID2D1GeometrySink_BeginFigure(s, p, D2D1_FIGURE_BEGIN_FILLED); ouvert = 1; }
            else if (o == 'L') { D2D1_POINT_2F p = { v[0], v[1] }; ID2D1GeometrySink_AddLine(s, p); }
            else if (o == 'C') { D2D1_BEZIER_SEGMENT p = { { v[0], v[1] }, { v[2], v[3] }, { v[4], v[5] } }; ID2D1GeometrySink_AddBezier(s, &p); }
            else if (o == 'Z' && ouvert) { ID2D1GeometrySink_EndFigure(s, D2D1_FIGURE_END_CLOSED); ouvert = 0; }
        }
        if (ouvert) ID2D1GeometrySink_EndFigure(s, D2D1_FIGURE_END_CLOSED);
        ID2D1GeometrySink_Close(s); LIBERER(s);
    }
    m._31 += (x - t / 2) * base._11; m._32 += (y - t / 2) * base._22; m._11 *= e; m._22 *= e; ID2D1RenderTarget_SetTransform(CIBLE, &m); ID2D1RenderTarget_FillGeometry(CIBLE, (ID2D1Geometry *)geos[n], (ID2D1Brush *)plume, NULL); ID2D1RenderTarget_SetTransform(CIBLE, &base);
}
/* des chiffres en points lumineux, sur une grille de 5 par 7 ; rend leur largeur. Sans pinceau (dessin = 0), il mesure seulement */
static float points(const wchar_t *s, float x, float y, float pas, float d, int dessin) {
    static const unsigned char F[][7] = { { 14, 17, 17, 17, 17, 17, 14 }, { 4, 12, 4, 4, 4, 4, 14 }, { 14, 17, 1, 2, 4, 8, 31 }, { 14, 17, 1, 6, 1, 17, 14 }, { 2, 6, 10, 18, 31, 2, 2 }, { 31, 16, 30, 1, 1, 17, 14 }, { 6, 8, 16, 30, 17, 17, 14 }, { 31, 1, 2, 4, 8, 8, 8 }, { 14, 17, 17, 14, 17, 17, 14 }, { 14, 17, 17, 15, 1, 2, 12 }, { 24, 25, 2, 4, 8, 19, 3 }, { 0, 0, 0, 31, 0, 0, 0 } };
    float o = x; int i, j, c;
    for (; *s; s++) {
        if (*s == L':') { if (dessin) { rond(x + d / 2, y + 2 * pas + d / 2, d / 2); rond(x + d / 2, y + 4 * pas + d / 2, d / 2); } x += 2 * pas; continue; }
        c = *s >= L'0' && *s <= L'9' ? *s - L'0' : *s == L'%' ? 10 : 11;
        if (dessin) for (j = 0; j < 7; j++) for (i = 0; i < 5; i++) if (F[c][j] >> (4 - i) & 1) rond(x + i * pas + d / 2, y + j * pas + d / 2, d / 2);
        x += 6 * pas;
    }
    return x - o - 2 * pas + d;
}
