#pragma once

#include "D3D12Module.h"
#include "DebugDrawPass.h"
#include <memory>

class Exercise4 : public D3D12Module
{
public:
    Exercise4(HWND hwnd);

    bool init() override;
    void renderExercise() override;

private:

    struct Vertex
    {
        Vector3 position;
        Vector2 uv;
    };

    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView;

    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pipelineState;

    std::unique_ptr<DebugDrawPass> debugDraw;
    ComPtr<ID3D12Resource> dogTexture;

    ComPtr<ID3D12DescriptorHeap> srvHeap;
    UINT srvDescriptorSize = 0;

    UINT samplerIndex = 0;

private:

    void setSamplerIndex(UINT index);
};