cbuffer U : register(b0)
{
    float4 _48_C : packoffset(c0);
    float4 _48_Q : packoffset(c1);
    float4 _48_Kq : packoffset(c2);
    float2 _48_R : packoffset(c3);
    float _48_T : packoffset(c3.z);
    float _48_V : packoffset(c3.w);
    float _48_AS : packoffset(c4);
    float _48_p0 : packoffset(c4.y);
    float _48_p1 : packoffset(c4.z);
    float _48_p2 : packoffset(c4.w);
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

void frag_main()
{
    float2 v = gl_FragCoord.xy / _48_R;
    float2 u = (v * _48_C.xy) + _48_C.zw;
    float3 m = 0.0f.xxx;
    float2 d = 0.0f.xx;
    m = M.SampleLevel(_M_sampler, u, 0.0f).xyz;
    float calque = 1.0f;
    float3 l = 0.0f.xxx;
    if (m.z < 0.0199999995529651641845703125f)
    {
        if (m.y > 0.0030000000260770320892333984375f)
        {
            float3 b = float3(0.001300000003539025783538818359375f, 1.2000000476837158203125f, 26.0f);
            float w = (m.y * _48_V) * (0.550000011920928955078125f + (0.449999988079071044921875f * sin(((_48_T * 0.37000000476837158203125f) + (u.x * 4.0f)) + (3.0f * sin(_48_T * 0.10999999940395355224609375f)))));
            d += (float2(sin(((_48_T * b.y) + (u.y * b.z)) + ((u.x * b.z) * 0.800000011920928955078125f)) + (0.3499999940395355224609375f * sin(((_48_T * b.y) * 2.2999999523162841796875f) + ((u.x * b.z) * 3.0f))), 0.300000011920928955078125f * cos(((_48_T * b.y) * 1.309999942779541015625f) + ((u.x * b.z) * 1.2999999523162841796875f))) * (w * b.x));
        }
    }
    float3 c = I.SampleLevel(_I_sampler, u + d, 0.0f).xyz;
    if (m.z > 0.0030000000260770320892333984375f)
    {
        float n = floor((m.y * 16.0f) + 0.5f);
        float2 param = float2(floor((_48_T * 0.550000011920928955078125f) + (n * 0.37000000476837158203125f)), n);
        float _233 = h1(param);
        float z = step(0.86000001430511474609375f, _233);
        float2 param_1 = float2(floor(_48_T * 15.0f), n + 3.0f);
        float _249 = h1(param_1);
        float f = 1.0f - ((z * 0.60000002384185791015625f) * step(0.4199999868869781494140625f, _249));
        f *= (1.0299999713897705078125f + (0.0900000035762786865234375f * sin((_48_T * (1.2000000476837158203125f + (0.12999999523162841796875f * n))) + (n * 2.0f))));
        c *= lerp(1.0f, f, m.z * min(_48_V, 1.0f));
    }
    float2 param_2 = gl_FragCoord.xy + _48_T.xx;
    float _291 = h1(param_2);
    o = float4(((c + ((_291 - 0.5f) / 255.0f).xxx) * calque) + l, calque);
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
