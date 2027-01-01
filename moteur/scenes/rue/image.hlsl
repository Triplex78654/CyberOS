cbuffer U : register(b0)
{
    float4 _113_C : packoffset(c0);
    float4 _113_Q : packoffset(c1);
    float4 _113_Kq : packoffset(c2);
    float2 _113_R : packoffset(c3);
    float _113_T : packoffset(c3.z);
    float _113_V : packoffset(c3.w);
    float _113_AS : packoffset(c4);
    float _113_p0 : packoffset(c4.y);
    float _113_p1 : packoffset(c4.z);
    float _113_p2 : packoffset(c4.w);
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

float cl(inout float x, float l)
{
    x /= l;
    return exp((-x) * x);
}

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
    float _66 = h1(param);
    float2 param_1 = i + float2(1.0f, 0.0f);
    float _73 = h1(param_1);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float _81 = h1(param_2);
    float2 param_3 = i + 1.0f.xx;
    float _86 = h1(param_3);
    return lerp(lerp(_66, _73, f.x), lerp(_81, _86, f.x), f.y);
}

void frag_main()
{
    float2 v = gl_FragCoord.xy / _113_R;
    float2 u = (v * _113_C.xy) + _113_C.zw;
    float3 m = 0.0f.xxx;
    float2 d = 0.0f.xx;
    m = M.SampleLevel(_M_sampler, u, 0.0f).xyz;
    float calque = 1.0f;
    float3 l = 0.0f.xxx;
    float n = floor(_113_T / 12.0f);
    float s = frac(_113_T / 12.0f) * 2.400000095367431640625f;
    if (s < 1.0f)
    {
        float _179;
        if ((n - (2.0f * floor(n / 2.0f))) < 0.5f)
        {
            _179 = s;
        }
        else
        {
            _179 = 1.0f - s;
        }
        float x = lerp(-0.20000000298023223876953125f, 1.2000000476837158203125f, _179);
        float param = u.x - x;
        float param_1 = 0.100000001490116119384765625f;
        float _203 = cl(param, param_1);
        float param_2 = u.y - 0.6349999904632568359375f;
        float param_3 = 0.026000000536441802978515625f;
        float _212 = cl(param_2, param_3);
        l = ((float3(0.300000011920928955078125f, 0.2790000140666961669921875f, 0.22800000011920928955078125f) * _113_V) * _203) * _212;
    }
    if (m.y > 0.0030000000260770320892333984375f)
    {
        float3 b = float3(0.00150000001303851604461669921875f, 1.10000002384185791015625f, 26.0f);
        float w = (m.y * _113_V) * (0.550000011920928955078125f + (0.449999988079071044921875f * sin(((_113_T * 0.37000000476837158203125f) + (u.x * 4.0f)) + (3.0f * sin(_113_T * 0.10999999940395355224609375f)))));
        d += (float2(sin(((_113_T * b.y) + (u.y * b.z)) + ((u.x * b.z) * 0.800000011920928955078125f)) + (0.3499999940395355224609375f * sin(((_113_T * b.y) * 2.2999999523162841796875f) + ((u.x * b.z) * 3.0f))), 0.300000011920928955078125f * cos(((_113_T * b.y) * 1.309999942779541015625f) + ((u.x * b.z) * 1.2999999523162841796875f))) * (w * b.x));
    }
    float3 c = I.SampleLevel(_I_sampler, u + d, 0.0f).xyz;
    if (m.x > 0.0030000000260770320892333984375f)
    {
        float3 f = float3(0.026000000536441802978515625f, 0.0f, 0.02999999932944774627685546875f);
        float2 q = float2((u.x - _113_Q.x) / _113_Q.y, u.y / _113_Q.z);
        float2 k = float2(f.x / _113_Q.y, f.y / _113_Q.z) * _113_V;
        float2 param_4 = u * float2(4.0f, 6.0f);
        float a = frac((_113_T * f.z) + br(param_4));
        float b_1 = frac(a + 0.5f);
        float3 s_1 = lerp(P.SampleLevel(_P_sampler, q - (k * (a - 0.5f)), 0.0f).xyz, P.SampleLevel(_P_sampler, q - (k * (b_1 - 0.5f)), 0.0f).xyz, abs((2.0f * a) - 1.0f).xxx);
        float3 e = c - P.SampleLevel(_P_sampler, q, 0.0f).xyz;
        float z = smoothstep(0.100000001490116119384765625f, 0.2599999904632568359375f, max(e.x, max(e.y, e.z)));
        if (z > 0.0f)
        {
            float2 param_5 = floor(u * float2(210.0f, 120.0f));
            float _443 = h1(param_5);
            float2 param_6 = float2(_443 * 97.0f, _113_T * 1.7000000476837158203125f);
            s_1 += ((max(e, 0.0f.xxx) * z) * (0.25f + (1.2999999523162841796875f * br(param_6))));
        }
        c = lerp(c, s_1, m.x.xxx);
    }
    c *= (1.0f + (((m.z * _113_V) * 0.4199999868869781494140625f) * sin((_113_T * 1.5f) + (floor(u.x * 12.0f) * 2.099999904632568359375f))));
    float2 param_7 = gl_FragCoord.xy + _113_T.xx;
    float _497 = h1(param_7);
    o = float4(((c + ((_497 - 0.5f) / 255.0f).xxx) * calque) + l, calque);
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
