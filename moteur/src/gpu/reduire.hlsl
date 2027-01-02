// Une petite copie de l'écran pour le verre : 16 lectures par point, passées en vraie lumière. R : 1 / taille de la cible
Texture2D A : register(t0); SamplerState S : register(s0);
cbuffer F : register(b0) { float4 D; float4 R; }
float4 main(float4 p : SV_Position) : SV_Target {
    float3 a = 0;
    [unroll] for (int i = 0; i < 4; i++) [unroll] for (int j = 0; j < 4; j++) { float3 c = A.SampleLevel(S, (p.xy + (float2(i, j) - 1.5) * .25) * R.xy, 0).rgb; a += c * (c * (c * .305306011 + .682171111) + .012522878); }
    return float4(a / 16, 1);
}
