#include "Globals.h"
#include "ModuleEditor.h"

#include "imgui.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx12.h"


bool ModuleEditor::init(
    HWND hwnd,
    ID3D12Device* device,
    ID3D12CommandQueue* commandQueue,
    DXGI_FORMAT rtvFormat,
    DXGI_FORMAT dsvFormat,
    UINT numFramesInFlight)
{
    // Create ImGui SRV Descriptor Heap
    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    heapDesc.NumDescriptors = descriptorCount;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

    HRESULT hr = device->CreateDescriptorHeap(
        &heapDesc,
        IID_PPV_ARGS(&srvHeap)
    );

    if (FAILED(hr))
    {
        OutputDebugStringA("Failed to create ImGui SRV Descriptor Heap\n");
        return false;
    }

    // Get descriptor size
    srvDescriptorSize = device->GetDescriptorHandleIncrementSize(
        D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV
    );

    // Create ImGui Context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    // Initialize Win32 Backend
    if (!ImGui_ImplWin32_Init(hwnd))
    {
        OutputDebugStringA("Failed to initialize ImGui Win32 Backend\n");
        ImGui::DestroyContext();
        return false;
    }

    // Initialize DirectX 12 Backend
    ImGui_ImplDX12_InitInfo initInfo = {};

    initInfo.Device = device;
    initInfo.CommandQueue = commandQueue;
    initInfo.NumFramesInFlight = numFramesInFlight;
    initInfo.RTVFormat = rtvFormat;
    initInfo.DSVFormat = dsvFormat;

    initInfo.UserData = this;

    initInfo.SrvDescriptorHeap = srvHeap.Get();
    initInfo.SrvDescriptorAllocFn = allocateSrv;
    initInfo.SrvDescriptorFreeFn = freeSrv;

    if (!ImGui_ImplDX12_Init(&initInfo))
    {
        OutputDebugStringA("Failed to initialize ImGui DX12 Backend\n");
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        return false;
    }

    // Set ImGui Style
    ImGui::StyleColorsDark();

    return true;
}

void ModuleEditor::beginFrame(float fps, float avgElapsedMs)
{
    ImGui_ImplDX12_NewFrame();
    ImGui_ImplWin32_NewFrame();

    ImGui::NewFrame();
    //ImGui::ShowDemoWindow();

    ImGui::Begin("Editor Information");

    //FPS
    ImGui::Text("FPS: %.1f", fps);
    ImGui::Text("Frame Time: %.3f ms", avgElapsedMs);

    ImGui::Separator();

    //Grid Axis
    ImGui::Text("Scene Configuration");

    ImGui::Checkbox("Show Grid", &showGrid);
    ImGui::Checkbox("Show Axis", &showAxis);

    ImGui::Separator();

    //Samplers
    ImGui::Text("Sampler Configuration");

    const char* samplerOptions[] =
    {
        "Wrap Bilinear",
        "Clamp Bilinear",
        "Wrap Point",
        "Clamp Point"
    };

    int currentSampler = static_cast<int>(samplerMode);

    if (ImGui::Combo("Sampler", &currentSampler, samplerOptions, IM_ARRAYSIZE(samplerOptions)))
    {
        samplerMode = static_cast<SamplerMode>(currentSampler);
    }

    ImGui::End();
}


void ModuleEditor::render(ID3D12GraphicsCommandList* commandList)
{
    ImGui::Render();

    ID3D12DescriptorHeap* descriptorHeaps[] =
    {
        srvHeap.Get()
    };

    commandList->SetDescriptorHeaps(1, descriptorHeaps);

    // Record ImGui Draw Commands
    ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(),commandList);
}

void ModuleEditor::cleanUp()
{
    ImGui_ImplDX12_Shutdown();
    ImGui_ImplWin32_Shutdown();

    ImGui::DestroyContext();

    srvHeap.Reset();
}



void ModuleEditor::allocateSrv(
    ImGui_ImplDX12_InitInfo* info,
    D3D12_CPU_DESCRIPTOR_HANDLE* outCpuHandle,
    D3D12_GPU_DESCRIPTOR_HANDLE* outGpuHandle)
{
    ModuleEditor* editor = static_cast<ModuleEditor*>(info->UserData);

    UINT index;

    if (!editor->freeDescriptors.empty())
    {
        index = editor->freeDescriptors.back();
        editor->freeDescriptors.pop_back();
    }
    else
    {
        if (editor->nextDescriptor >= descriptorCount)
        {
            OutputDebugStringA("ImGui SRV Descriptor Heap is full\n");
            assert(false);
            return;
        }

        index = editor->nextDescriptor++;
    }

    *outCpuHandle = editor->srvHeap->GetCPUDescriptorHandleForHeapStart();
    outCpuHandle->ptr += SIZE_T(index) * editor->srvDescriptorSize;

    *outGpuHandle = editor->srvHeap->GetGPUDescriptorHandleForHeapStart();
    outGpuHandle->ptr += UINT64(index) * editor->srvDescriptorSize;
}

void ModuleEditor::freeSrv(
    ImGui_ImplDX12_InitInfo* info,
    D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle,
    D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle)
{
    ModuleEditor* editor = static_cast<ModuleEditor*>(info->UserData);

    D3D12_CPU_DESCRIPTOR_HANDLE heapStart =
        editor->srvHeap->GetCPUDescriptorHandleForHeapStart();

    UINT index = UINT(
        (cpuHandle.ptr - heapStart.ptr) / editor->srvDescriptorSize
    );

    if (index < descriptorCount)
    {
        editor->freeDescriptors.push_back(index);
    }
}