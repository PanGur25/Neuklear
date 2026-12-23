/* The interface, for Direct3D 9 with OLD defined and for 11 and 12 without.
 * "python src/build_shaders.py" makes neuklear_system_d3d_shaders.h out of it. */
#ifdef OLD
float4 place : register(c0);
sampler2D picture : register(s0);
#define SAMPLE(uv) tex2D(picture, uv)
#define POSITION_OUT POSITION
#define COLOR_OUT COLOR0
#else
cbuffer constants : register(b0) { float4 place; };
SamplerState smooth : register(s0);
Texture2D picture : register(t0);
#define SAMPLE(uv) picture.Sample(smooth, uv)
#define POSITION_OUT SV_POSITION
#define COLOR_OUT SV_TARGET
#endif

struct corner {
    float4 ink : COLOR0;
    float2 uv : TEXCOORD0;
    float4 at : POSITION_OUT;
};

corner vertices(float2 at : POSITION, float2 uv : TEXCOORD0, float4 color : COLOR0)
{
    corner c;
    c.ink = float4(color.rgb * color.a, color.a);
    c.uv = uv;
    c.at = float4(at * place.xy + place.zw, 0, 1);
    return c;
}

/* The colours of the texture are already multiplied by their opacity. */
float4 pixels(float4 ink : COLOR0, float2 uv : TEXCOORD0) : COLOR_OUT
{
    return SAMPLE(uv) * ink;
}

/* They are not: a texture of the program. */
float4 straight_pixels(float4 ink : COLOR0, float2 uv : TEXCOORD0) : COLOR_OUT
{
    float4 c = SAMPLE(uv);
    return float4(c.rgb * c.a, c.a) * ink;
}
