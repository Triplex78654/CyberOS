/* Une image de vidéo (luminosité et couleur séparées) qui couvre l'écran.
   C : cadrage. Q.x : 1 si la vidéo utilise toute la plage de valeurs. Q.y : 1 pour les couleurs des vieilles vidéos (BT.601), sinon BT.709. */
cbuffer U : register(b0) { float4 C; float4 Q; float4 Kq; float2 R; float T; float V; float AS; float3 vide; };
Texture2D<float> Y : register(t0); Texture2D<float2> UV : register(t1); SamplerState S : register(s0);
float4 main(float4 p : SV_Position) : SV_Target
{
    float2 u = p.xy / R * C.xy + C.zw; float y = Y.Sample(S, u); float2 c = UV.Sample(S, u) - 128.0 / 255;
    if (Q.x < .5) { y = (y - 16.0 / 255) * (255.0 / 219); c *= 255.0 / 224; }
    float4 k = Q.y > .5 ? float4(1.402, .344136, .714136, 1.772) : float4(1.5748, .187324, .468124, 1.8556);
    return float4(saturate(float3(y + k.x * c.y, y - k.y * c.x - k.z * c.y, y + k.w * c.x)), 1);
}
