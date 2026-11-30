// Temporary until the texture is bound: shows the interpolated UVs as a colour (red = u, green = v)
float4 main(float2 coords : TEXCOORD) : SV_TARGET
{
    return float4(coords, 0.0, 1.0);
}
