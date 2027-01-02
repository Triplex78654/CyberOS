// Le verre des gadgets et de la barre : une plaque sombre et lisse. Derrière, le fond devient une lumière douce ;
// seuls les derniers points avant le bord courbent encore l'image, avec un fin reflet qui suit l'arrondi.
// G taille, rayon, échelle (points par unité) ; Q taille de l'écran, place de la plaque ; O place dans la cible (points), opacité, ombre
// V voile en haut, voile en bas, plafond de lumière, force du reflet ; E encre du voile, couleurs (1 = comme le fond)
Texture2D A : register(t0); Texture2D B : register(t1); SamplerState S : register(s0);
cbuffer V : register(b0) { float4 G, Q, O, V, E; }
static const float3 L = float3(.2126, .7152, .0722);
float3 bord(float2 p) {                 // distance au bord (positive dedans), et direction vers le bord ; coins un peu plus pleins qu'un cercle
    float2 m = G.xy * .5, q = abs(p) - (m - G.z), e = max(q, 0), g; float d, n = 2.5;
    if (q.x > 0 && q.y > 0) {
        float2 w = max(e / G.z, 1e-4); float l = pow(pow(w.x, n) + pow(w.y, n), 1 / n);
        g = float2(pow(w.x / l, n - 1), pow(w.y / l, n - 1)); float k = length(g); d = (1 - l) * G.z / k; g /= k;
    } else if (q.x > q.y) { d = G.z - q.x; g = float2(1, 0); } else { d = G.z - q.y; g = float2(0, 1); }
    return float3(d, g * (p < 0 ? -1 : 1));
}
float4 main(float4 pos : SV_Position) : SV_Target {
    float2 c = (pos.xy - O.xy) / G.w, m = G.xy * .5, u = (Q.zw + c) / Q.xy; float3 b = bord(c - m); float couvre = saturate(b.x * G.w + .5);
    float loin = max(0, -bord(c - m - float2(0, 6)).x), ombre = O.w * exp(-loin * loin / 190);
    if (couvre <= 0) return float4(0, 0, 0, ombre) * O.z;
    float3 doux = B.SampleLevel(S, u, 0).rgb, a = doux;
    float t = saturate(1 - b.x / 9); a = lerp(a, A.SampleLevel(S, u + b.yz * (t * t * 22) / Q.xy, 0).rgb, t * .7);      // le bord courbe l'image
    float l = dot(a, L), v; a = max(0, lerp(l.xxx, a, E.w)); v = V.z * (1 - exp(-l / V.z)); a *= v / max(l, 1e-4);       // jamais trop clair : le texte reste lisible
    float y = saturate(c.y / G.y); a = lerp(a, E.rgb, lerp(V.x, V.y, y * y * (3 - 2 * y)));
    float k = dot(b.yz, float2(-.44, -.9)), f = saturate(1.25 - abs(b.x - .6) * 1.25 * min(G.w, 1.6));                    // le reflet : une ligne d'un point
    a += f * V.w * (.022 + .38 * pow(saturate(k), 1.7) + .10 * pow(saturate(-k), 2.5)) * (.55 + 2.2 * saturate(doux + .08));
    a += V.w * .012 * saturate(1 - b.x / 5) * saturate(k);
    a = saturate(a); a = a <= .0031308 ? a * 12.92 : 1.055 * pow(max(a, 1e-6), 1 / 2.4) - .055;
    a += (frac(52.9829189 * frac(dot(pos.xy, float2(.06711056, .00583715)))) - .5) / 255;
    return float4(saturate(a) * couvre, couvre + (1 - couvre) * ombre) * O.z;
}
