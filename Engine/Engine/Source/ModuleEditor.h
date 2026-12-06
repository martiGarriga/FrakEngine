#pragma once

#include "Globals.h"
#include "backends/imgui_impl_dx12.h"

#include <vector>

class ModuleEditor
{
public:
    bool init(HWND hwnd, ID3D12Device* device, ID3D12CommandQueue* commandQueue,DXGI_FORMAT rtvFormat, 
        DXGI_FORMAT dsvFormat, UINT numFramesInFlight);

    void beginFrame(float fps, float avgElapsedMs);
    void render(ID3D12GraphicsCommandList* commandList);
    void cleanUp();

    bool isGridEnabled() const { return showGrid; }
    bool isAxisEnabled() const { return showAxis; }
    enum class SamplerMode
    {
        WrapBilinear = 0,
        ClampBilinear,
        WrapPoint,
        ClampPoint
    };
    SamplerMode getSamplerMode() const { return samplerMode; }

private:
    static void allocateSrv(
        ImGui_ImplDX12_InitInfo* info,
        D3D12_CPU_DESCRIPTOR_HANDLE* outCpuHandle,
        D3D12_GPU_DESCRIPTOR_HANDLE* outGpuHandle
    );

    static void freeSrv(
        ImGui_ImplDX12_InitInfo* info,
        D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle,
        D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle
    );

    ComPtr<ID3D12DescriptorHeap> srvHeap;
    UINT srvDescriptorSize = 0;

    static constexpr UINT descriptorCount = 128;
    UINT nextDescriptor = 0;
    std::vector<UINT> freeDescriptors;

    bool showGrid = true;
    bool showAxis = true;
    SamplerMode samplerMode = SamplerMode::WrapBilinear;
};