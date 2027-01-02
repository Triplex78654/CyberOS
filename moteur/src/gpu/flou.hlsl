// Flou doux, dans un sens à la fois, calculé en vraie lumière. D : pas et largeur du flou, niveau lu ; R : 1 / taille de la cible
Texture2D A : register(t0); SamplerState S : register(s0);
cbuffer F : register(b0) { float4 D; float4 R; }
float4 main(float4 p : SV_Position) : SV_Target {
    float2 u = p.xy * R.xy; float3 a = 0; float w = 0;
    [loop] for (int i = -7; i <= 7; i++) { float k = exp(-(float)(i * i) / (2 * D.z * D.z)); a += A.SampleLevel(S, u + D.xy * i, D.w).rgb * k; w += k; }
    return float4(a / w, 1);
}
