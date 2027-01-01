cbuffer U : register(b0)
{
    float4 _37_C : packoffset(c0);
    float4 _37_Q : packoffset(c1);
    float4 _37_Kq : packoffset(c2);
    float2 _37_R : packoffset(c3);
    float _37_T : packoffset(c3.z);
    float _37_V : packoffset(c3.w);
    float _37_AS : packoffset(c4);
    float _37_p0 : packoffset(c4.y);
    float _37_p1 : packoffset(c4.z);
    float _37_p2 : packoffset(c4.w);
};


static float4 b;
static float4 o;
static float2 a;
static float y;

struct SPIRV_Cross_Input
{
    float4 b : TEXCOORD0;
    float y : TEXCOORD1;
    nointerpolation float2 a : TEXCOORD2;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

void frag_main()
{
    float e = dot(b.xy, b.xy);
    float2 k = smoothstep(0.0f.xx, 0.14000000059604644775390625f.xx, min(b.zw, 1.0f.xx - b.zw));
    o = float4(((((_37_Kq.xyz * a.x) * ((1.10000002384185791015625f * exp((-e) * 900.0f)) + (0.3400000035762786865234375f * exp((-e) * 70.0f)))) * k.x) * k.y) * smoothstep(-1.08000004291534423828125f, -0.939999997615814208984375f, y), 0.0f);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    b = stage_input.b;
    a = stage_input.a;
    y = stage_input.y;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
