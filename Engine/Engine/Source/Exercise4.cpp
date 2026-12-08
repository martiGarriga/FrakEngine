#include "Globals.h"
#include "Exercise4.h"
#include "ReadData.h"
#include "Application.h"

Exercise4::Exercise4(HWND hwnd, ModuleCamera* camera) : D3D12Module(hwnd), camera(camera)
{
}

bool Exercise4::init()
{
    if (!D3D12Module::init())
        return false;

    CreateVertexBuffer();

    CreateRootSignature();

    if (!CreatePipelineState())
        return false;

    debugDraw = std::make_unique<DebugDrawPass>(getDevice(), getCommandQueue());

    if (!createSRVHeap())
        return false;

    if (!CreateEditor())
        return false;

    if (!CreateTexture())
        return false;

    return true;
}

void Exercise4::CalculateMVP(Matrix& mvp,Matrix& view,Matrix& proj,UINT& width,UINT& height)
{
    Matrix model = Matrix::CreateTranslation(0.0f, 0.0f, 0.0f);

    view = camera->getViewMatrix();

    getWindowSize(width, height);

    if (height > 0)
    {
        camera->setAspectRatio(
            static_cast<float>(width) / static_cast<float>(height)
        );
    }

    proj = camera->getProjectionMatrix();

    mvp = (model * view * proj).Transpose();
}

void Exercise4::renderExercise()
{
    editor->beginFrame(app->getFPS(), app->getAvgElapsedMs());
    UINT samplerIndex = static_cast<UINT>(editor->getSamplerMode());
    //setSamplerIndex(3);
    // Model
    //Matrix model = Matrix::Identity;
    Matrix mvp; 
    Matrix view;  
    Matrix proj; 
    UINT width, height; 

    CalculateMVP(mvp, view, proj, width, height);

    RenderTexturedQuad(mvp);

    // Debug Draw - Grid
    if (editor->isGridEnabled())
    {
        dd::xzSquareGrid(-10.0f, 10.0f, 0.0f, 1.0f, dd::colors::LightGray);
    }

    if (editor->isAxisEnabled())
    {
        dd::axisTriad(ddConvert(Matrix::Identity), 0.1f, 1.0f);
    }

    // Debug Draw - Record
    debugDraw->record(getCommandList(), width, height, view, proj);

    editor->render(getCommandList());
}

bool Exercise4::cleanUp()
{
    Flush();

    if (editor)
    {
        editor->cleanUp();
        editor.reset();
    }

    return D3D12Module::cleanUp();
}

void Exercise4::CreateVertexBuffer()
{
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

    getResources().CreateDefaultBuffer(
        sizeof(vertices),
        vertices,
        sizeof(vertices),
        vertexBuffer,
        vertexBufferUpload
    );

    executeResourceCommands();

    vertexBufferUpload.Reset();

    vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
    vertexBufferView.SizeInBytes = sizeof(vertices);
    vertexBufferView.StrideInBytes = sizeof(Vertex);
}

void Exercise4::CreateRootSignature()
{
    CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc = {};
    CD3DX12_ROOT_PARAMETER rootParameters[3] = {};

    rootParameters[0].InitAsConstants(sizeof(Matrix) / sizeof(UINT32), 0);

    CD3DX12_DESCRIPTOR_RANGE descriptorRange = {};
    descriptorRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0);

    rootParameters[1].InitAsDescriptorTable(1, &descriptorRange, D3D12_SHADER_VISIBILITY_PIXEL);

    rootParameters[2].InitAsConstants(1, 1, 0, D3D12_SHADER_VISIBILITY_PIXEL);

    D3D12_STATIC_SAMPLER_DESC samplerDesc[4] = {};

    samplerDesc[0].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    samplerDesc[0].AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    samplerDesc[0].AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    samplerDesc[0].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    samplerDesc[0].MipLODBias = 0.0f;
    samplerDesc[0].MaxAnisotropy = 1;
    samplerDesc[0].ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS;
    samplerDesc[0].BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
    samplerDesc[0].MinLOD = 0.0f;
    samplerDesc[0].MaxLOD = D3D12_FLOAT32_MAX;
    samplerDesc[0].ShaderRegister = 0;
    samplerDesc[0].RegisterSpace = 0;
    samplerDesc[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

    //Sampler 1: Clamp Bilinear
    samplerDesc[1] = samplerDesc[0];
    samplerDesc[1].AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    samplerDesc[1].AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    samplerDesc[1].AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    samplerDesc[1].ShaderRegister = 1;

    //Sampler 2: Wrap Point
    samplerDesc[2] = samplerDesc[0];
    samplerDesc[2].Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
    samplerDesc[2].ShaderRegister = 2;

    //Sampler 3: Clamp Point
    samplerDesc[3] = samplerDesc[2];
    samplerDesc[3].AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    samplerDesc[3].AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    samplerDesc[3].AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    samplerDesc[3].ShaderRegister = 3;

    rootSignatureDesc.Init(
        3,
        rootParameters,
        4,
        samplerDesc,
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
}

bool Exercise4::CreatePipelineState() 
{
    auto dataVS = DX::ReadData(L"Exercise4VS.cso");
    auto dataPS = DX::ReadData(L"Exercise4PS.cso");

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};

    psoDesc.pRootSignature = rootSignature.Get();

    psoDesc.VS = { dataVS.data(), dataVS.size() };
    psoDesc.PS = { dataPS.data(), dataPS.size() };

    D3D12_INPUT_ELEMENT_DESC inputLayout[] =
    {
        {
            "MY_POSITION",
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

    HRESULT hrPSO = getDevice()->CreateGraphicsPipelineState(
        &psoDesc,
        IID_PPV_ARGS(&pipelineState)
    );

    if (FAILED(hrPSO))
    {
        OutputDebugStringA("Failed to create Graphics Pipeline State\n");
		return false;
    }

    return true;
}

bool Exercise4::createSRVHeap()
{
    D3D12_DESCRIPTOR_HEAP_DESC srvHeapDesc = {};
    srvHeapDesc.NumDescriptors = 1;
    srvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    srvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    srvHeapDesc.NodeMask = 0;

    HRESULT hr = getDevice()->CreateDescriptorHeap(
        &srvHeapDesc,
        IID_PPV_ARGS(&srvHeap));

    if (FAILED(hr))
    {
        OutputDebugStringA("Failed to create SRV descriptor heap.\n");
        return false;
    }

    srvDescriptorSize = getDevice()->GetDescriptorHandleIncrementSize(
        D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

    return true;
}

bool Exercise4::CreateEditor()
{
    editor = std::make_unique<ModuleEditor>();

    if (!editor->init(
        getWindowHandle(),
        getDevice(),
        getCommandQueue(),
        DXGI_FORMAT_R8G8B8A8_UNORM,
        DXGI_FORMAT_D32_FLOAT,
        2))
    {
        return false;
    }

    return true;
}

bool Exercise4::CreateTexture()
{
    ComPtr<ID3D12Resource> uploadBuffer;

    beginResourceCommands();

    if (!getResources().CreateTextureFromFile(
        L"Textures\\dog.dds",
        dogTexture,
        uploadBuffer))
    {
        return false;
    }

    D3D12_RESOURCE_DESC textureDesc = dogTexture->GetDesc();

    OutputDebugStringA(
        ("Texture Width: " + std::to_string(textureDesc.Width) +
            "\nTexture Height: " + std::to_string(textureDesc.Height) +
            "\nMip Levels: " + std::to_string(textureDesc.MipLevels) +
            "\n").c_str()
    );

    executeResourceCommands();

    uploadBuffer.Reset();

    D3D12_CPU_DESCRIPTOR_HANDLE srvHandle =
        srvHeap->GetCPUDescriptorHandleForHeapStart();

    D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
    srvDesc.Format = dogTexture->GetDesc().Format;
    srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    srvDesc.Texture2D.MostDetailedMip = 0;
    srvDesc.Texture2D.MipLevels = dogTexture->GetDesc().MipLevels;
    srvDesc.Texture2D.ResourceMinLODClamp = 0.0f;

    getDevice()->CreateShaderResourceView(
        dogTexture.Get(),
        &srvDesc,
        srvHandle
    );

    return true;
}

void Exercise4::RenderTexturedQuad(const Matrix& mvp)
{
    getCommandList()->SetGraphicsRootSignature(rootSignature.Get());

    ID3D12DescriptorHeap* descriptorHeaps[] =
    {
        srvHeap.Get()
    };

    // Set Descriptor Heaps
    getCommandList()->SetDescriptorHeaps(1, descriptorHeaps);

    // Set SRV Descriptor Table
    D3D12_GPU_DESCRIPTOR_HANDLE srvGpuHandle = srvHeap->GetGPUDescriptorHandleForHeapStart();
    getCommandList()->SetGraphicsRootDescriptorTable(1, srvGpuHandle);

    // Root Constants
    getCommandList()->SetGraphicsRoot32BitConstants(0, sizeof(Matrix) / sizeof(UINT32), &mvp, 0);

    // Sampler Selection
    getCommandList()->SetGraphicsRoot32BitConstants(2, 1, &samplerIndex, 0);

    // Pipeline State
    getCommandList()->SetPipelineState(pipelineState.Get());

    // Vertex Buffer
    getCommandList()->IASetVertexBuffers(0, 1, &vertexBufferView);

    // Primitive Topology
    getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    D3D12_VERTEX_BUFFER_VIEW vb = vertexBufferView;
    // Draw
    getCommandList()->DrawInstanced(6, 1, 0, 0);
}

void Exercise4::setSamplerIndex(UINT index)
{
    if (index > 3)
        return;

    samplerIndex = index;
}
