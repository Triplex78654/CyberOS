cbuffer U : register(b0)
{
    float4 _63_C : packoffset(c0);
    float4 _63_Q : packoffset(c1);
    float4 _63_Kq : packoffset(c2);
    float2 _63_R : packoffset(c3);
    float _63_T : packoffset(c3.z);
    float _63_V : packoffset(c3.w);
    float _63_AS : packoffset(c4);
    float _63_p0 : packoffset(c4.y);
    float _63_p1 : packoffset(c4.z);
    float _63_p2 : packoffset(c4.w);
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

void vert_main()
{
    float2 s = float2(float(gl_VertexIndex & 1), float(gl_VertexIndex >> 1));
    float2 t = (s * 2.0f) - 1.0f.xx;
    float2 p0 = _63_C.zw * float2(_63_AS, 1.0f);
    float2 p1 = p0 + (_63_C.xy * float2(_63_AS, 1.0f));
    int n = gl_InstanceIndex;
    float f = float(n % 3);
    float j = float(n / 3);
    float2 z = float2(30.0f + (f * 26.0f), 1.7000000476837158203125f + (f * 0.89999997615814208984375f)) * 0.800000011920928955078125f;
    float nx = ceil(((p1.x - p0.x) + ((p1.y - p0.y) * 0.100000001490116119384765625f)) * z.x) + 1.0f;
    float w = floor((j + 0.5f) / nx);
    float k = (floor((p0.x + (p0.y * 0.100000001490116119384765625f)) * z.x) + j) - (w * nx);
    float2 param = float2(k, f);
    float _160 = h1(param);
    float v = (_160 * 19.0f) - (_63_T * (4.19999980926513671875f + (f * 1.2999999523162841796875f)));
    float l = floor((p0.y * z.y) + v) + w;
    float2 param_1 = float2(k, (l - (256.0f * floor(l / 256.0f))) + (f * 31.0f));
    float _199 = h1(param_1);
    float h = _199;
    float q = lerp(0.25f, 0.62000000476837158203125f, s.y);
    float2 p;
    p.y = ((l + q) - v) / z.y;
    p.x = ((((k + 0.20000000298023223876953125f) + (0.60000002384185791015625f * frac(h * 37.0f))) + (t.x * (0.054999999701976776123046875f - (0.00999999977648258209228515625f * f)))) / z.x) - (p.y * 0.100000001490116119384765625f);
    b = float4(t.x, q, 0.0f, 0.0f);
    a = float2((0.4600000083446502685546875f - (f * 0.10999999940395355224609375f)) * 0.62000000476837158203125f, 0.0f);
    bool _264 = h < 0.4199999868869781494140625f;
    bool _277;
    if (_264)
    {
        _277 = l <= floor((p1.y * z.y) + v);
    }
    else
    {
        _277 = _264;
    }
    bool ok = _277;
    y = p.y;
    float2 u = ((p / float2(_63_AS, 1.0f)) - _63_C.zw) / _63_C.xy;
    float4 _302;
    if (ok)
    {
        _302 = float4((u.x * 2.0f) - 1.0f, 1.0f - (u.y * 2.0f), 0.0f, 1.0f);
    }
    else
    {
        _302 = float4(2.0f, 2.0f, 2.0f, 1.0f);
    }
    gl_Position = _302;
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
