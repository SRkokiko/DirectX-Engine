#include "Globals.h"
#include "Exercise4.h"

#include "Modules/ModuleD3D12.h"
#include "Modules/ModuleResources.h"
#include "Modules/ModuleShaderDescriptors.h"
#include "Modules/ModuleSampler.h"
#include "Modules/ModuleDebugDraw.h"

#include "ReadData.h"

// ---------------------------------------------------------------------------
// Public interface
// ---------------------------------------------------------------------------

Exercise4::Exercise4(ModuleD3D12* d3d12, ModuleResources* resources, ModuleShaderDescriptors* shaderDescriptors, ModuleSampler* samplers, ModuleDebugDraw* debugDraw) : d3d12(d3d12), resources(resources), shaderDescriptors(shaderDescriptors), samplers(samplers), debugDraw(debugDraw)
{
}

bool Exercise4::init()
{
    return createVertexBuffer() && createTexture() && createRootSignature() && createPSO();
}

void Exercise4::render()
{
    // ImGui is already inside a frame: ModuleEditor::preRender() called NewFrame before any render(),
    // so this only works from render(), not from update() or preRender().
    // TODO: exercises know about ImGui here, while only ModuleEditor should. We could add a drawGui() interface
    // that exercises implement and a ViewExerciseControls (owned by ModuleEditor, given the hub through its
    // constructor) that iterates the active exercises and calls it, so the hub itself never touches ImGui.
    if (ImGui::Begin("Exercise 4: Samplers"))
    {
        ImGui::Combo("Filter", &filter, "Point\0Linear\0Anisotropic\0");
        ImGui::Combo("Address mode", &addressMode, "Wrap\0Mirror\0Clamp\0Border\0");
        ImGui::SliderFloat("UV range", &uvRange, 1.0f, 5.0f, "%.2f");
        ImGui::SliderFloat("Quad scale", &quadScale, 0.05f, 4.0f, "%.2f", ImGuiSliderFlags_Logarithmic);
        ImGui::SliderFloat("Rotation X", &rotationX, -85.0f, 85.0f, "%.0f deg");
        if (ImGui::Button("Reset"))
        {
            uvRange = 1.4f;
            quadScale = 1.0f;
            rotationX = 0.0f;
        }
    }
    ImGui::End();

    ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();

    UINT width, height;
    d3d12->getBackBufferSize(width, height);

    // NOTE: ModuleExerciseHub already cleared the back buffer, but bound it without a depth buffer.
    // Re-bind the same render target together with the DSV (so only this exercise needs a D32_FLOAT PSO) and clear the depth
    const D3D12_CPU_DESCRIPTOR_HANDLE rtv = d3d12->getCurrentRtvHandle();
    const D3D12_CPU_DESCRIPTOR_HANDLE dsv = d3d12->getDsvHandle();
    commandList->OMSetRenderTargets(1, &rtv, FALSE, &dsv);
    commandList->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

    // The list was reset without a PSO, so everything the draw needs is set here
    commandList->SetGraphicsRootSignature(rootSignature.Get());
    commandList->SetPipelineState(pso.Get());

    // The heaps must be bound before setting descriptor tables: one CBV/SRV/UAV heap and one sampler heap at a time
    ID3D12DescriptorHeap* descriptorHeaps[] = { shaderDescriptors->getHeap(), samplers->getHeap() };
    commandList->SetDescriptorHeaps(_countof(descriptorHeaps), descriptorHeaps);
    commandList->SetGraphicsRootDescriptorTable(1, shaderDescriptors->getGPUHandle(textureSrvIndex));
    // Dynamic samplers: switching sampler is just pointing the table at another slot of the heap
    commandList->SetGraphicsRootDescriptorTable(2, samplers->getGPUHandle(ModuleSampler::Filter(filter), ModuleSampler::AddressMode(addressMode)));

    commandList->IASetVertexBuffers(0, 1, &vertexBufferView);
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    D3D12_VIEWPORT viewport{ 0.0f, 0.0f, float(width), float(height), 0.0f, 1.0f };
    D3D12_RECT scissor{ 0, 0, LONG(width), LONG(height) };
    commandList->RSSetViewports(1, &viewport);
    commandList->RSSetScissorRects(1, &scissor);

    const Matrix model = Matrix::CreateScale(quadScale) * Matrix::CreateRotationX(XMConvertToRadians(rotationX));
    const Matrix view = Matrix::CreateLookAt(Vector3(0.0f, 10.0f, 10.0f), Vector3::Zero, Vector3::Up);
    const float aspect = float(width) / float(height);
    const Matrix proj = Matrix::CreatePerspectiveFieldOfView(XM_PIDIV4, aspect, 0.1f, 1000.0f);

    // Mirrors the vertex shader's cbuffer: the MVP matrix followed by the UV range
    struct Constants
    {
        Matrix mvp;
        float uvRange;
    };

    Constants constants;
    constants.mvp = (model * view * proj).Transpose(); // SimpleMath is row-major and pre-multiplies; HLSL expects column-major, hence the transpose
    constants.uvRange = uvRange;

    // Must come after SetGraphicsRootSignature: the signature defines the layout, the command list holds the values
    commandList->SetGraphicsRoot32BitConstants(0, sizeof(Constants) / sizeof(UINT32), &constants, 0);

    commandList->DrawInstanced(6, 1, 0, 0);

    // Orientation aids: floor grid on the XZ plane and the XYZ axes at the world origin.
    // ModuleDebugDraw draws them at the end of the frame into the render target and depth buffer bound above
    dd::xzSquareGrid(-10.0f, 10.0f, 0.0f, 1.0f, dd::colors::LightGray);
    dd::axisTriad(ddConvert(Matrix::Identity), 0.1f, 1.0f);
    debugDraw->setCamera(view, proj);
}

bool Exercise4::cleanUp()
{
    pso.Reset();
    rootSignature.Reset();
    texture.Reset();
    vertexBuffer.Reset();
    return true;
}

// ---------------------------------------------------------------------------
// Private helpers
// ---------------------------------------------------------------------------

bool Exercise4::createVertexBuffer()
{
    // Local (model) space: the vertex shader will bring these to clip space with the MVP matrix.
    // The UVs span [0, 1]; the vertex shader widens them around the centre by the UV range so the address modes become visible
    struct Vertex
    {
        Vector3 position;
        Vector2 uv;
    };

    const Vertex vertices[6] =
    {
        { Vector3(-1.0f, -1.0f, 0.0f), Vector2(0.0f, 1.0f) },
        { Vector3(-1.0f,  1.0f, 0.0f), Vector2(0.0f, 0.0f) },
        { Vector3( 1.0f,  1.0f, 0.0f), Vector2(1.0f, 0.0f) },
        { Vector3(-1.0f, -1.0f, 0.0f), Vector2(0.0f, 1.0f) },
        { Vector3( 1.0f,  1.0f, 0.0f), Vector2(1.0f, 0.0f) },
        { Vector3( 1.0f, -1.0f, 0.0f), Vector2(1.0f, 1.0f) }
    };

    vertexBuffer = resources->createDefaultBuffer(vertices, sizeof(vertices), D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
    if (!vertexBuffer)
        return false;

    // A vertex buffer view needs no descriptor heap: it is just address, total size and stride
    vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
    vertexBufferView.SizeInBytes = sizeof(vertices);
    vertexBufferView.StrideInBytes = sizeof(Vertex);

    return true;
}

bool Exercise4::createTexture()
{
    texture = resources->createTextureFromFile("Assets/Textures/dog.dds");
    if (!texture)
        return false;

    // nullptr desc: default SRV of the whole texture, all its mips
    textureSrvIndex = shaderDescriptors->createSRV(texture.Get());
    return textureSrvIndex != ModuleShaderDescriptors::INVALID_INDEX;
}

bool Exercise4::createRootSignature()
{
    // Three root parameters: the MVP matrix and the UV range as root constants (b0, vertex shader), a table with the texture SRV (t0)
    // and a table with the sampler (s0), both for the pixel shader. Samplers need a table of their own.
    // The flag lets the Input Assembler read the vertex buffer
    CD3DX12_DESCRIPTOR_RANGE srvRange, sampRange;
    srvRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0);     // 1 SRV at t0
    sampRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, 1, 0); // 1 sampler at s0

    CD3DX12_ROOT_PARAMETER rootParameters[3] = {};
    rootParameters[0].InitAsConstants((sizeof(Matrix) + sizeof(float)) / sizeof(UINT32), 0, 0, D3D12_SHADER_VISIBILITY_VERTEX); // 16 floats of the matrix + the UV range
    rootParameters[1].InitAsDescriptorTable(1, &srvRange, D3D12_SHADER_VISIBILITY_PIXEL);
    rootParameters[2].InitAsDescriptorTable(1, &sampRange, D3D12_SHADER_VISIBILITY_PIXEL);

    CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc = {};
    rootSignatureDesc.Init(_countof(rootParameters), rootParameters, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

    ComPtr<ID3DBlob> blob;
    if (FAILED(D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr)))
    {
        LOG_ERROR("Failed to serialize root signature");
        return false;
    }

    if (FAILED(d3d12->getDevice()->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rootSignature))))
    {
        LOG_ERROR("Failed to create root signature");
        return false;
    }

    return true;
}

bool Exercise4::createPSO()
{
    // ReadData throws if a .cso can't be found (next to the exe or in the working directory)
    std::vector<uint8_t> dataVS, dataPS;
    try
    {
        dataVS = DX::ReadData(L"Exercise4VS.cso");
        dataPS = DX::ReadData(L"Exercise4PS.cso");
    }
    catch (const std::exception&)
    {
        LOG_ERROR("Failed to read the Exercise4 shaders (.cso)");
        return false;
    }

    // The semantic names must match the vertex shader's inputs: float3 position : POSITION, float2 texCoord : TEXCOORD
    D3D12_INPUT_ELEMENT_DESC inputLayout[] =
    {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,                                D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,    0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
    };

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
    psoDesc.pRootSignature = rootSignature.Get();
    psoDesc.VS = { dataVS.data(), dataVS.size() };
    psoDesc.PS = { dataPS.data(), dataPS.size() };
    psoDesc.InputLayout = { inputLayout, _countof(inputLayout) };
    psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
    psoDesc.NumRenderTargets = 1;
    psoDesc.SampleDesc = { 1, 0 };
    psoDesc.SampleMask = 0xffffffff;
    psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
    psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
    psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT); // depth test and write enabled, LESS

    if (FAILED(d3d12->getDevice()->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso))))
    {
        LOG_ERROR("Failed to create the Exercise4 PSO");
        return false;
    }

    return true;
}
