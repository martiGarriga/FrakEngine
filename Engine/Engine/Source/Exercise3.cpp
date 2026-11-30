#include "Globals.h"
#include "Exercise3.h"

Exercise3::Exercise3(HWND hwnd)
    : D3D12Module(hwnd)
{
}

bool Exercise3::init()
{
    if (!D3D12Module::init())
        return false;

    Vertex vertices[3] =
    {
        { -1.0f, -1.0f, 0.0f },
        {  0.0f,  1.0f, 0.0f },
        {  1.0f, -1.0f, 0.0f }
    };

    beginResourceCommands();

    getResources().CreateDefaultBuffer(sizeof(vertices),vertices,sizeof(vertices),vertexBuffer);

    executeResourceCommands();

    vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
    vertexBufferView.SizeInBytes = sizeof(vertices);
    vertexBufferView.StrideInBytes = sizeof(Vertex);

    CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc;
    CD3DX12_ROOT_PARAMETER rootParameters;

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

    return true;
}

void Exercise3::renderExercise()
{
}