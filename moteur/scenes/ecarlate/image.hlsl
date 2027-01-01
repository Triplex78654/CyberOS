cbuffer U : register(b0)
{
    float4 _98_C : packoffset(c0);
    float4 _98_Q : packoffset(c1);
    float4 _98_Kq : packoffset(c2);
    float2 _98_R : packoffset(c3);
    float _98_T : packoffset(c3.z);
    float _98_V : packoffset(c3.w);
    float _98_AS : packoffset(c4);
    float _98_p0 : packoffset(c4.y);
    float _98_p1 : packoffset(c4.z);
    float _98_p2 : packoffset(c4.w);
};

Texture2D<float4> M : register(t3);
SamplerState _M_sampler : register(s3);
Texture2D<float4> I : register(t1);
SamplerState _I_sampler : register(s1);
Texture2D<float4> P : register(t2);
SamplerState _P_sampler : register(s2);

static float4 gl_FragCoord;
static float4 o;

struct SPIRV_Cross_Input
{
    float4 gl_FragCoord : SV_Position;
};

struct SPIRV_Cross_Output
{
    float4 o : SV_Target0;
};

float h1(inout float2 p)
{
    p = frac(p * float2(123.339996337890625f, 456.209991455078125f));
    p += dot(p, p + 45.31999969482421875f.xx).xx;
    return frac(p.x * p.y);
}

float br(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = (f * f) * (3.0f.xx - (f * 2.0f));
    float2 param = i;
    float _61 = h1(param);
    float2 param_1 = i + float2(1.0f, 0.0f);
    float _68 = h1(param_1);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float _76 = h1(param_2);
    float2 param_3 = i + 1.0f.xx;
    float _81 = h1(param_3);
    return lerp(lerp(_61, _68, f.x), lerp(_76, _81, f.x), f.y);
}

void frag_main()
{
    float2 v = gl_FragCoord.xy / _98_R;
    float2 u = (v * _98_C.xy) + _98_C.zw;
    float3 m = 0.0f.xxx;
    float2 d = 0.0f.xx;
    m = M.SampleLevel(_M_sampler, u, 0.0f).xyz;
    float calque = 1.0f;
    float3 l = 0.0f.xxx;
    if (m.y > 0.0030000000260770320892333984375f)
    {
        float3 b = float3(0.0024000001139938831329345703125f, 1.0499999523162841796875f, 15.0f);
        float w = (m.y * _98_V) * (0.550000011920928955078125f + (0.449999988079071044921875f * sin(((_98_T * 0.37000000476837158203125f) + (u.x * 4.0f)) + (3.0f * sin(_98_T * 0.10999999940395355224609375f)))));
        d += (float2(sin(((_98_T * b.y) + (u.y * b.z)) + ((u.x * b.z) * 0.800000011920928955078125f)) + (0.3499999940395355224609375f * sin(((_98_T * b.y) * 2.2999999523162841796875f) + ((u.x * b.z) * 3.0f))), 0.300000011920928955078125f * cos(((_98_T * b.y) * 1.309999942779541015625f) + ((u.x * b.z) * 1.2999999523162841796875f))) * (w * b.x));
    }
    float3 c = I.SampleLevel(_I_sampler, u + d, 0.0f).xyz;
    if (m.x > 0.0030000000260770320892333984375f)
    {
        float2 param = floor(u * float2(24.0f, 14.0f));
        float _274 = h1(param);
        float2 param_1 = float2(_274 * 97.0f, _98_T * 1.89999997615814208984375f);
        c *= (1.0f + (((m.x * _98_V) * smoothstep(0.5f, 0.800000011920928955078125f, dot(c, 0.3400000035762786865234375f.xxx))) * ((1.5f * br(param_1)) - 0.85000002384185791015625f)));
    }
    if (m.z > 0.0030000000260770320892333984375f)
    {
        float2 k = float2(0.0500000007450580596923828125f, -0.10999999940395355224609375f) * _98_V;
        float2 param_2 = u * 26.0f;
        float a = frac((_98_T * 0.4199999868869781494140625f) + (br(param_2) * 0.699999988079071044921875f));
        float b_1 = frac(a + 0.5f);
        float3 s = lerp(I.SampleLevel(_I_sampler, u - (k * (a - 0.5f)), 0.0f).xyz, I.SampleLevel(_I_sampler, u - (k * (b_1 - 0.5f)), 0.0f).xyz, abs((2.0f * a) - 1.0f).xxx);
        float2 param_3 = float2(dot(u, float2(12.0f, 9.0f)) - (_98_T * 2.400000095367431640625f), dot(u, float2(-60.0f, 27.0f)));
        c = lerp(c, s * (0.959999978542327880859375f + (0.2199999988079071044921875f * br(param_3))), m.z.xxx);
    }
    float2 param_4 = gl_FragCoord.xy + _98_T.xx;
    float _385 = h1(param_4);
    o = float4(((c + ((_385 - 0.5f) / 255.0f).xxx) * calque) + l, calque);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    gl_FragCoord = stage_input.gl_FragCoord;
    gl_FragCoord.w = 1.0 / gl_FragCoord.w;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.o = o;
    return stage_output;
}
