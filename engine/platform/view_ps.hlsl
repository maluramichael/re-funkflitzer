// The race view on the graphics card: for every window pixel the picture column and row from two lookup textures
// (the same ViewMap the software path uses, so no rounding of the card decides which pixel is shown), the palette
// index from the picture and its colour from the palette. view_ps.h holds the compiled shader:
//   fxc /nologo /T ps_2_0 /E main /Fo view_ps.cso view_ps.hlsl
// (view_ps.h lists the DWORDs of view_ps.cso without its comment tokens, the ones starting with 0x....fffe.)
sampler picture : register(s0);  // L8: one palette index per texel
sampler columns : register(s1);  // R32F, window width x 1: u of the picture column, negative outside the picture
sampler rows : register(s2);     // R32F, window height x 1: v of the picture row, negative outside
sampler palette : register(s3);  // 256 x 1

float4 main(float2 at : TEXCOORD0) : COLOR {
    const float u = tex2D(columns, float2(at.x, 0.5)).r;
    const float v = tex2D(rows, float2(at.y, 0.5)).r;
    const float index = tex2D(picture, float2(u, v)).r;
    const float4 colour = tex2D(palette, float2(index * (255.0 / 256.0) + 0.5 / 256.0, 0.5));
    return min(u, v) < 0 ? float4(0, 0, 0, 1) : colour;
}
