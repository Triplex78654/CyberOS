cbuffer U : register(b0)
{
    float4 _119_C : packoffset(c0);
    float4 _119_Q : packoffset(c1);
    float4 _119_Kq : packoffset(c2);
    float2 _119_R : packoffset(c3);
    float _119_T : packoffset(c3.z);
    float _119_V : packoffset(c3.w);
    float _119_AS : packoffset(c4);
    float _119_p0 : packoffset(c4.y);
    float _119_p1 : packoffset(c4.z);
    float _119_p2 : packoffset(c4.w);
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
    float _82 = h1(param);
    float2 param_1 = i + float2(1.0f, 0.0f);
    float _89 = h1(param_1);
    float2 param_2 = i + float2(0.0f, 1.0f);
    float _97 = h1(param_2);
    float2 param_3 = i + 1.0f.xx;
    float _102 = h1(param_3);
    return lerp(lerp(_82, _89, f.x), lerp(_97, _102, f.x), f.y);
}

float2 h2(float2 p)
{
    float2 param = p;
    float _50 = h1(param);
    float n = _50;
    float2 param_1 = (p + n.xx) + 3.7000000476837158203125f.xx;
    float _60 = h1(param_1);
    return float2(n, _60);
}

void frag_main()
{
    float2 v = gl_FragCoord.xy / _119_R;
    float2 u = (v * _119_C.xy) + _119_C.zw;
    float3 m = 0.0f.xxx;
    float2 d = 0.0f.xx;
    m = M.SampleLevel(_M_sampler, u, 0.0f).xyz;
    float calque = 1.0f;
    float3 l = 0.0f.xxx;
    if (m.y > 0.0030000000260770320892333984375f)
    {
        float3 b = float3(0.0041999998502433300018310546875f, 1.14999997615814208984375f, 16.0f);
        float w = (m.y * _119_V) * (0.550000011920928955078125f + (0.449999988079071044921875f * sin(((_119_T * 0.37000000476837158203125f) + (u.x * 4.0f)) + (3.0f * sin(_119_T * 0.10999999940395355224609375f)))));
        d += (float2(sin(((_119_T * b.y) + (u.y * b.z)) + ((u.x * b.z) * 0.800000011920928955078125f)) + (0.3499999940395355224609375f * sin(((_119_T * b.y) * 2.2999999523162841796875f) + ((u.x * b.z) * 3.0f))), 0.300000011920928955078125f * cos(((_119_T * b.y) * 1.309999942779541015625f) + ((u.x * b.z) * 1.2999999523162841796875f))) * (w * b.x));
    }
    float3 c = I.SampleLevel(_I_sampler, u + d, 0.0f).xyz;
    if (m.x > 0.0030000000260770320892333984375f)
    {
        float3 f = float3(0.034000001847743988037109375f, 0.0f, 0.026000000536441802978515625f);
        float2 q = float2((u.x - _119_Q.x) / _119_Q.y, u.y / _119_Q.z);
        float2 k = float2(f.x / _119_Q.y, f.y / _119_Q.z) * _119_V;
        float2 param = u * float2(4.0f, 6.0f);
        float a = frac((_119_T * f.z) + br(param));
        float b_1 = frac(a + 0.5f);
        float3 s = lerp(P.SampleLevel(_P_sampler, q - (k * (a - 0.5f)), 0.0f).xyz, P.SampleLevel(_P_sampler, q - (k * (b_1 - 0.5f)), 0.0f).xyz, abs((2.0f * a) - 1.0f).xxx);
        float3 e = c - P.SampleLevel(_P_sampler, q, 0.0f).xyz;
        float z = smoothstep(0.100000001490116119384765625f, 0.2599999904632568359375f, max(e.x, max(e.y, e.z)));
        if (z > 0.0f)
        {
            float2 param_1 = floor(u * float2(210.0f, 120.0f));
            float _391 = h1(param_1);
            float2 param_2 = float2(_391 * 97.0f, _119_T * 1.7000000476837158203125f);
            s += ((max(e, 0.0f.xxx) * z) * (0.25f + (1.2999999523162841796875f * br(param_2))));
        }
        c = lerp(c, s, m.x.xxx);
    }
    float n = floor(_119_T / 19.0f);
    float s_1 = frac(_119_T / 19.0f) * 19.0f;
    bool _425 = s_1 < 1.0f;
    bool _431;
    if (_425)
    {
        _431 = m.x > 0.0030000000260770320892333984375f;
    }
    else
    {
        _431 = _425;
    }
    if (_431)
    {
        float2 param_3 = float2(n, 7.0f);
        float2 r = h2(param_3);
        float2 g = normalize(float2((r.x > 0.5f) ? (-0.89999997615814208984375f) : 0.89999997615814208984375f, 0.4000000059604644775390625f));
        float2 z_1 = ((u - float2(0.25f + (0.5f * r.x), 0.039999999105930328369140625f + (0.20000000298023223876953125f * r.y))) * float2(_119_AS, 1.0f)) - ((g * s_1) * 0.60000002384185791015625f);
        float l_1 = -dot(z_1, g);
        c += (float3(0.86000001430511474609375f, 0.939999997615814208984375f, 1.0f) * ((((m.x * step(0.0f, l_1)) * smoothstep(0.23999999463558197021484375f * sin(3.1400001049041748046875f * s_1), 0.0f, l_1)) * smoothstep(0.0024000001139938831329345703125f, 0.0f, abs(dot(z_1, float2(-g.y, g.x))))) * sin(3.1400001049041748046875f * s_1)));
    }
    float2 param_4 = gl_FragCoord.xy + _119_T.xx;
    float _526 = h1(param_4);
    o = float4(((c + ((_526 - 0.5f) / 255.0f).xxx) * calque) + l, calque);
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
