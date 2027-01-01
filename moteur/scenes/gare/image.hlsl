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
    float3 c = I.SampleLevel(_I_sampler, u + d, 0.0f).xyz;
    if (m.x > 0.0030000000260770320892333984375f)
    {
        float3 f = float3(0.034000001847743988037109375f, 0.00200000009499490261077880859375f, 0.02999999932944774627685546875f);
        float2 q = float2((u.x - _98_Q.x) / _98_Q.y, u.y / _98_Q.z);
        float2 k = float2(f.x / _98_Q.y, f.y / _98_Q.z) * _98_V;
        float2 param = u * float2(4.0f, 6.0f);
        float a = frac((_98_T * f.z) + br(param));
        float b = frac(a + 0.5f);
        float3 s = lerp(P.SampleLevel(_P_sampler, q - (k * (a - 0.5f)), 0.0f).xyz, P.SampleLevel(_P_sampler, q - (k * (b - 0.5f)), 0.0f).xyz, abs((2.0f * a) - 1.0f).xxx);
        float3 e = c - P.SampleLevel(_P_sampler, q, 0.0f).xyz;
        float z = smoothstep(0.100000001490116119384765625f, 0.2599999904632568359375f, max(e.x, max(e.y, e.z)));
        if (z > 0.0f)
        {
            float2 param_1 = floor(u * float2(210.0f, 120.0f));
            float _271 = h1(param_1);
            float2 param_2 = float2(_271 * 97.0f, _98_T * 1.7000000476837158203125f);
            s += ((max(e, 0.0f.xxx) * z) * (0.25f + (1.2999999523162841796875f * br(param_2))));
        }
        c = lerp(c, s, m.x.xxx);
    }
    if (m.z > 0.0030000000260770320892333984375f)
    {
        float2 param_3 = (u * float2(3.0f, 6.0f)) + float2(_98_T * 0.039999999105930328369140625f, _98_T * 0.008000000379979610443115234375f);
        float2 param_4 = (u * float2(7.0f, 13.0f)) - float2(_98_T * 0.054999999701976776123046875f, (-_98_T) * 0.01200000010430812835693359375f);
        float n = (0.60000002384185791015625f * br(param_3)) + (0.4000000059604644775390625f * br(param_4));
        c += ((float3(0.0500000007450580596923828125f, 0.0599999986588954925537109375f, 0.119999997317790985107421875f) * (m.z * _98_V)) * smoothstep(0.3400000035762786865234375f, 0.819999992847442626953125f, n));
    }
    float2 param_5 = gl_FragCoord.xy + _98_T.xx;
    float _363 = h1(param_5);
    o = float4(((c + ((_363 - 0.5f) / 255.0f).xxx) * calque) + l, calque);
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
