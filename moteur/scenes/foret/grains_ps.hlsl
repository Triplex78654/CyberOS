cbuffer U : register(b0)
{
    float4 _13_C : packoffset(c0);
    float4 _13_Q : packoffset(c1);
    float4 _13_Kq : packoffset(c2);
    float2 _13_R : packoffset(c3);
    float _13_T : packoffset(c3.z);
    float _13_V : packoffset(c3.w);
    float _13_AS : packoffset(c4);
    float _13_p0 : packoffset(c4.y);
    float _13_p1 : packoffset(c4.z);
    float _13_p2 : packoffset(c4.w);
};


static float4 o;
static float2 a;
static float4 b;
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
    o = float4((((_13_Kq.xyz * a.x) * (1.0f - smoothstep(0.0f, 1.0f, abs(b.x)))) * smoothstep(0.25f, 0.5f, b.y)) * (1.0f - smoothstep(0.560000002384185791015625f, 0.62000000476837158203125f, b.y)), 0.0f);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    a = stage_input.a;
    b = stage_input.b;
    y = stage_input.y;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
