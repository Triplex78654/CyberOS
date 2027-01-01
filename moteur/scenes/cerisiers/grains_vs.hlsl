cbuffer U : register(b0)
{
    float4 _84_C : packoffset(c0);
    float4 _84_Q : packoffset(c1);
    float4 _84_Kq : packoffset(c2);
    float2 _84_R : packoffset(c3);
    float _84_T : packoffset(c3.z);
    float _84_V : packoffset(c3.w);
    float _84_AS : packoffset(c4);
    float _84_p0 : packoffset(c4.y);
    float _84_p1 : packoffset(c4.z);
    float _84_p2 : packoffset(c4.w);
};


static float4 gl_Position;
static int gl_VertexIndex;
static int gl_InstanceIndex;
static float4 b;
static float2 a;
static float y;

struct SPIRV_Cross_Input
{
    uint gl_VertexIndex : SV_VertexID;
    uint gl_InstanceIndex : SV_InstanceID;
};

struct SPIRV_Cross_Output
{
    float4 b : TEXCOORD0;
    float y : TEXCOORD1;
    nointerpolation float2 a : TEXCOORD2;
    float4 gl_Position : SV_Position;
};

float h1(inout float2 p)
{
    p = frac(p * float2(123.339996337890625f, 456.209991455078125f));
    p += dot(p, p + 45.31999969482421875f.xx).xx;
    return frac(p.x * p.y);
}

float2 h2(float2 p)
{
    float2 param = p;
    float _47 = h1(param);
    float n = _47;
    float2 param_1 = (p + n.xx) + 3.7000000476837158203125f.xx;
    float _57 = h1(param_1);
    return float2(n, _57);
}

void vert_main()
{
    float2 s = float2(float(gl_VertexIndex & 1), float(gl_VertexIndex >> 1));
    float2 t = (s * 2.0f) - 1.0f.xx;
    float2 p0 = _84_C.zw * float2(_84_AS, 1.0f);
    float2 p1 = p0 + (_84_C.xy * float2(_84_AS, 1.0f));
    int n = gl_InstanceIndex;
    float f = float(2 - (n % 3));
    float j = float(n / 3);
    float z = 6.0f * (1.0f + (f * 0.5f));
    float v = (((_84_T * 1.14999997615814208984375f) * (1.0f - (0.119999997317790985107421875f * f))) * z) * 0.100000001490116119384765625f;
    float nx = ceil((p1.x - p0.x) * z) + 1.0f;
    float q = floor((j + 0.5f) / nx);
    float l = floor((p0.y * z) - v) + q;
    float2 param = float2(l - (256.0f * floor(l / 256.0f)), f);
    float _192 = h1(param);
    float x = ((0.4000000059604644775390625f * sin(((_84_T * 0.5f) + (l * 1.7000000476837158203125f)) + f)) + (_192 * 9.0f)) - (((_84_T * 0.89999997615814208984375f) * z) * 0.100000001490116119384765625f);
    float2 g = float2((floor((p0.x * z) + x) + j) - (q * nx), l);
    float2 e = g - (floor(g / 256.0f.xx) * 256.0f);
    float2 param_1 = e + (f * 13.0f).xx;
    float2 h = h2(param_1);
    float2 param_2 = e + 5.0f.xx;
    float2 c = ((g + 0.5f.xx) + ((h2(param_2) - 0.5f.xx) * 0.20000000298023223876953125f)) + (0.100000001490116119384765625f * sin((_84_T * (0.800000011920928955078125f + h.y)) + (h.y * 6.30000019073486328125f))).xx;
    float r = ((_84_T * (0.5f + h.y)) * ((h.y > 0.5f) ? 1.0f : (-1.0f))) + (h.x * 20.0f);
    float _289;
    if (false)
    {
        _289 = 1.0f;
    }
    else
    {
        _289 = lerp(0.2199999988079071044921875f, 0.62000000476837158203125f, abs(cos((_84_T * (1.0f + h.y)) + (h.x * 30.0f))));
    }
    float w = _289;
    float2 d = (t * float2(1.0f, w)) * 0.104999996721744537353515625f;
    c += float2((cos(r) * d.x) - (sin(r) * d.y), (sin(r) * d.x) + (cos(r) * d.y));
    float2 p = (c + float2(-x, v)) / z.xx;
    b = float4(t, 0.0f, 0.0f);
    a = float2(0.920000016689300537109375f * (1.0f - (f * 0.20000000298023223876953125f)), 0.550000011920928955078125f + ((0.449999988079071044921875f * w) / 0.62000000476837158203125f));
    bool _378 = h.x < 0.36000001430511474609375f;
    bool _390;
    if (_378)
    {
        _390 = l <= floor((p1.y * z) - v);
    }
    else
    {
        _390 = _378;
    }
    bool ok = _390;
    y = p.y;
    float2 u = ((p / float2(_84_AS, 1.0f)) - _84_C.zw) / _84_C.xy;
    float4 _415;
    if (ok)
    {
        _415 = float4((u.x * 2.0f) - 1.0f, 1.0f - (u.y * 2.0f), 0.0f, 1.0f);
    }
    else
    {
        _415 = float4(2.0f, 2.0f, 2.0f, 1.0f);
    }
    gl_Position = _415;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    gl_VertexIndex = int(stage_input.gl_VertexIndex);
    gl_InstanceIndex = int(stage_input.gl_InstanceIndex);
    vert_main();
    SPIRV_Cross_Output stage_output;
    stage_output.gl_Position = gl_Position;
    stage_output.b = b;
    stage_output.a = a;
    stage_output.y = y;
    return stage_output;
}
