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
    float f = float(n & 1);
    float j = float(n >> 1);
    float z = 6.0f * (1.0f + (f * 0.699999988079071044921875f));
    float nx = ceil((p1.x - p0.x) * z) + 1.0f;
    float w = floor((j + 0.5f) / nx);
    float2 x = (float2(sin((_84_T * 0.12999999523162841796875f) + (f * 3.0f)), cos((_84_T * 0.10999999940395355224609375f) + (f * 2.0f))) * 0.4000000059604644775390625f) + float2(0.0f, (_84_T * 0.319999992847442626953125f) * (1.0f + (f * 0.300000011920928955078125f)));
    float2 g = floor((p0 * z) + x) + float2(j - (w * nx), w);
    float2 param = (g - (floor(g / 256.0f.xx) * 256.0f)) + (f * 19.0f).xx;
    float2 h = h2(param);
    float2 c = 0.5f.xx + (float2(sin((_84_T * (0.300000011920928955078125f + h.x)) + (h.y * 6.30000019073486328125f)), cos((_84_T * (0.25f + (h.y * 0.5f))) + (h.x * 40.0f))) * 0.2700000107288360595703125f);
    float2 r = clamp(c + (t * 0.300000011920928955078125f), 0.0f.xx, 1.0f.xx);
    float k = 0.5f + (0.5f * sin((_84_T * (0.89999997615814208984375f + (h.y * 1.5f))) + (h.x * 60.0f)));
    float2 p = ((g + r) - x) / z.xx;
    b = float4(r - c, r);
    a = float2(k * k, 0.0f);
    bool _297 = h.x < 0.2599999904632568359375f;
    bool _311;
    if (_297)
    {
        _311 = g.y <= floor((p1.y * z) + x.y);
    }
    else
    {
        _311 = _297;
    }
    bool ok = _311;
    y = p.y;
    float2 u = ((p / float2(_84_AS, 1.0f)) - _84_C.zw) / _84_C.xy;
    float4 _336;
    if (ok)
    {
        _336 = float4((u.x * 2.0f) - 1.0f, 1.0f - (u.y * 2.0f), 0.0f, 1.0f);
    }
    else
    {
        _336 = float4(2.0f, 2.0f, 2.0f, 1.0f);
    }
    gl_Position = _336;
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
