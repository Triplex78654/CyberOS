// Pose une feuille déjà dessinée (textes, icônes), point pour point. O : sa place dans la cible, opacité
Texture2D A : register(t0);
cbuffer V : register(b0) { float4 O; }
float4 main(float4 p : SV_Position) : SV_Target { return A.Load(int3(p.xy - O.xy, 0)) * O.z; }
