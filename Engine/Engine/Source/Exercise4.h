#pragma once

#include "D3D12Module.h"
#include "DebugDrawPass.h"
#include "ModuleEditor.h"
#include "ModuleCamera.h"
#include <memory>

class Exercise4 : public D3D12Module
{
public:
    Exercise4(HWND hwnd, ModuleCamera* camera);

    bool init() override;
    void renderExercise() override;
    bool cleanUp() override;

private:

    struct Vertex
    {
        Vector3 position;
        Vector2 uv;
    };

    ComPtr<ID3D12Resource> vertexBuffer;
    ComPtr<ID3D12Resource> vertexBufferUpload;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView;

    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pipelineState;

    std::unique_ptr<DebugDrawPass> debugDraw;
    ComPtr<ID3D12Resource> dogTexture;

    ComPtr<ID3D12DescriptorHeap> srvHeap;
    UINT srvDescriptorSize = 0;

    UINT samplerIndex = 0;
    
    std::unique_ptr<ModuleEditor> editor;

    ModuleCamera* camera = nullptr;

private:

	//Initialization
    void CreateVertexBuffer();
    void CreateRootSignature();
    bool CreatePipelineState();
    bool createSRVHeap();
    bool CreateEditor();
    bool CreateTexture();
    void CalculateMVP(Matrix& mvp, Matrix& view,Matrix& proj,UINT& width,UINT& height);
    void RenderTexturedQuad(const Matrix& mvp);

    void setSamplerIndex(UINT index);
};