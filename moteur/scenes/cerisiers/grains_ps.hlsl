cbuffer U : register(b0)
{
    float4 _32_C : packoffset(c0);
    float4 _32_Q : packoffset(c1);
    float4 _32_Kq : packoffset(c2);
    float2 _32_R : packoffset(c3);
    float _32_T : packoffset(c3.z);
    float _32_V : packoffset(c3.w);
    float _32_AS : packoffset(c4);
    float _32_p0 : packoffset(c4.y);
    float _32_p1 : packoffset(c4.z);
    float _32_p2 : packoffset(c4.w);
};


static float4 b;
static float2 a;
static float4 o;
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
    float m = (1.0f - smoothstep(0.7200000286102294921875f, 1.0f, length(b.xy))) * a.x;
    o = float4((_32_Kq.xyz * a.y) * m, m);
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
