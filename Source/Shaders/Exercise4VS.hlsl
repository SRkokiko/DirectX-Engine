cbuffer Transforms : register(b0)
{
    float4x4 mvp;     // mvp = model * view * projection
    float uvRange;    // extent of the texture coordinates, centred on 0.5: 1 = [0, 1], 3 = [-1, 2]
};

struct VertexOutput
{
    float2 texCoord : TEXCOORD;
    float4 position : SV_POSITION;
};

VertexOutput main(float3 position : POSITION, float2 texCoord : TEXCOORD)
{
    VertexOutput output;
    output.position = mul(float4(position, 1.0), mvp); // Pre-multiply vector by MVP matrix
    output.texCoord = (texCoord - 0.5) * uvRange + 0.5; // base UVs are in [0, 1]; scaling them around the centre pushes them outside to show the address modes
    return output;
}
