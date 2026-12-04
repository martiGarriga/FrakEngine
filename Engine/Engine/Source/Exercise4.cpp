#include "Globals.h"
#include "Exercise4.h"
#include "ReadData.h"

Exercise4::Exercise4(HWND hwnd) : D3D12Module(hwnd)
{
}

bool Exercise4::init()
{
    if (!D3D12Module::init())
        return false;

    static Vertex vertices[6] =
    {
        { Vector3(-1.0f, -1.0f, 0.0f), Vector2(-0.2f,  1.2f) },
        { Vector3(-1.0f,  1.0f, 0.0f), Vector2(-0.2f, -0.2f) },
        { Vector3(1.0f,  1.0f, 0.0f), Vector2(1.2f, -0.2f) },

        { Vector3(-1.0f, -1.0f, 0.0f), Vector2(-0.2f,  1.2f) },
        { Vector3(1.0f,  1.0f, 0.0f), Vector2(1.2f, -0.2f) },
        { Vector3(1.0f, -1.0f, 0.0f), Vector2(1.2f,  1.2f) }
    };

    beginResourceCommands();

    getResources().CreateDefaultBuffer(sizeof(vertices), vertices, sizeof(vertices), vertexBuffer);

    executeResourceCommands();

    vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
    vertexBufferView.SizeInBytes = sizeof(vertices);
    vertexBufferView.StrideInBytes = sizeof(Vertex);

    CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc = {};
    CD3DX12_ROOT_PARAMETER rootParameters = {};

    rootParameters.InitAsConstants(sizeof(Matrix) / sizeof(UINT32), 0);

    rootSignatureDesc.Init(
        1,
        &rootParameters,
        0,
        nullptr,
        D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT
    );

    ComPtr<ID3DBlob> rootSignatureBlob;

    D3D12SerializeRootSignature(
        &rootSignatureDesc,
        D3D_ROOT_SIGNATURE_VERSION_1,
        &rootSignatureBlob,
        nullptr
    );

    getDevice()->CreateRootSignature(
        0,
        rootSignatureBlob->GetBufferPointer(),
        rootSignatureBlob->GetBufferSize(),
        IID_PPV_ARGS(&rootSignature)
    );

    auto dataVS = DX::ReadData(L"Exercise4VS.cso");
    auto dataPS = DX::ReadData(L"Exercise2PS.cso");

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};

    psoDesc.pRootSignature = rootSignature.Get();

    psoDesc.VS = { dataVS.data(), dataVS.size() };
    psoDesc.PS = { dataPS.data(), dataPS.size() };

    D3D12_INPUT_ELEMENT_DESC inputLayout[] =
    {
        {
            "POSITION",
            0,
            DXGI_FORMAT_R32G32B32_FLOAT,
            0,
            0,
            D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
            0
        },
        {
            "TEXCOORD",
            0,
            DXGI_FORMAT_R32G32_FLOAT,
            0,
            D3D12_APPEND_ALIGNED_ELEMENT,
            D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
            0
        }
    };

    psoDesc.InputLayout = { inputLayout,sizeof(inputLayout) / sizeof(D3D12_INPUT_ELEMENT_DESC) };
    psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;

    psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    psoDesc.NumRenderTargets = 1;

    psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
    psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);

    psoDesc.SampleDesc = { 1, 0 };
    psoDesc.SampleMask = 0xffffffff;

    psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
    psoDesc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;

    psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);

    /*bool createdPSO = SUCCEEDED(getDevice()->CreateGraphicsPipelineState(&psoDesc,IID_PPV_ARGS(&pipelineState)));

    if (!createdPSO)
    {
        OutputDebugStringA("Failed to create Graphics Pipeline State\n");
        return false;
    }*/

    HRESULT hrPSO = getDevice()->CreateGraphicsPipelineState(
        &psoDesc,
        IID_PPV_ARGS(&pipelineState)
    );

    bool createdPSO = SUCCEEDED(hrPSO);

    if (FAILED(hrPSO))
    {
        OutputDebugStringA("ERROR: Failed to create Graphics Pipeline State\n");
        return false;
    }

    debugDraw = std::make_unique<DebugDrawPass>(getDevice(), getCommandQueue());

    // Load texture

    ComPtr<ID3D12Resource> uploadBuffer;

    beginResourceCommands();

    if (!getResources().createTextureFromFile(L"..\\..\\Textures\\dog.dds",dogTexture,uploadBuffer))
    {
        return false;
    }

    executeResourceCommands();

    uploadBuffer.Reset();

    return true;
}

void Exercise4::renderExercise()
{
    // Model
    //Matrix model = Matrix::Identity;
    Matrix model = Matrix::CreateTranslation(0.0f, 1.0f, 0.0f);

    // View
    Matrix view = Matrix::CreateLookAt(Vector3(0.0f, 10.0f, 10.0f), Vector3::Zero, Vector3::Up);

    // Projection
    UINT width, height;
    getWindowSize(width, height);

    float aspect = float(width) / float(height);
    float fov = XM_PIDIV4;

    Matrix proj = Matrix::CreatePerspectiveFieldOfView(fov, aspect, 0.1f, 1000.0f);

    dd::xzSquareGrid(-10.0f, 10.0f, 0.0f, 1.0f, dd::colors::LightGray, true);

    dd::axisTriad(ddConvert(Matrix::Identity), 0.1f, 1.0f, true);

    debugDraw->record(getCommandList(), width, height, view, proj);

    // MVP
    Matrix mvp = (model * view * proj).Transpose();

    // Root Signature
    getCommandList()->SetGraphicsRootSignature(rootSignature.Get());

    // Root Constants
    getCommandList()->SetGraphicsRoot32BitConstants(0, sizeof(Matrix) / sizeof(UINT32), &mvp, 0);

    // Pipeline State
    getCommandList()->SetPipelineState(pipelineState.Get());

    // Vertex Buffer
    getCommandList()->IASetVertexBuffers(0, 1, &vertexBufferView);

    // Primitive Topology
    getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    D3D12_VERTEX_BUFFER_VIEW vb = vertexBufferView;
    // Draw
    getCommandList()->DrawInstanced(6, 1, 0, 0);

    // Debug Draw - Grid
    dd::xzSquareGrid(-10.0f, 10.0f, 0.0f, 1.0f, dd::colors::LightGray);

    // Debug Draw - Axis
    dd::axisTriad(ddConvert(Matrix::Identity), 0.1f, 1.0f);

    // Debug Draw - Record
    debugDraw->record(getCommandList(), width, height, view, proj);
}
