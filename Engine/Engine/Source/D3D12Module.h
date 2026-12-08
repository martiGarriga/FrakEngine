#pragma once
#include "Module.h"
#include "ModuleResources.h"

class D3D12Module : public Module 
{
public:
	
	//Constructor
	D3D12Module(HWND hwnd);
	
	//Lifecycle
	bool init() override;
	void preRender() override;
	void render() override;
	void postRender() override;
	bool cleanUp() override;

protected:

	// Exercise rendering
	virtual void renderExercise() = 0;

	// DirectX 12 access
	ID3D12Device5* getDevice() const
	{
		return device.Get();
	}

	ID3D12GraphicsCommandList* getCommandList() const
	{
		return commandList.Get();
	}

	ID3D12CommandQueue* getCommandQueue() const
	{
		return commandQueue.Get();
	}

	HWND getWindowHandle() const
	{
		return hwnd;
	}

	// Resource commands
	void beginResourceCommands();
	void executeResourceCommands();

	ModuleResources& getResources()
	{
		return resources;
	}

	// Window information
	void getWindowSize(UINT& width, UINT& height) const
	{
		DXGI_SWAP_CHAIN_DESC desc = {};
		swapChain->GetDesc(&desc);

		width = desc.BufferDesc.Width;
		height = desc.BufferDesc.Height;
	}

	// Synchronization
	void Flush();


private:

	// Window
	HWND hwnd = nullptr;

	// DXGI
	ComPtr<IDXGIFactory6> factory;
	ComPtr<IDXGIAdapter4> adapter;
	ComPtr<IDXGISwapChain3> swapChain;

	// Device
	ComPtr<ID3D12Device5> device;

	// Swap chain buffers
	static constexpr UINT bufferCount = 2;
	ComPtr<ID3D12Resource> backBuffers[bufferCount];

	// Command system
	ComPtr<ID3D12CommandQueue> commandQueue;
	ComPtr<ID3D12CommandAllocator> commandAllocators[bufferCount];
	ComPtr<ID3D12GraphicsCommandList> commandList;

	// Render Target View
	ComPtr<ID3D12DescriptorHeap> rtvHeap;
	UINT rtvDescriptorSize = 0;

	// Depth Stencil
	ComPtr<ID3D12Resource> depthBuffer;
	ComPtr<ID3D12DescriptorHeap> dsvHeap;
	UINT dsvDescriptorSize = 0;

	// Synchronization
	ComPtr<ID3D12Fence> fence;
	UINT64 fenceValue = 0;
	UINT64 _fenceValues[bufferCount] = { 0 };
	HANDLE fenceEvent = nullptr;
	UINT currentIndex = 0;

	// Resources
	ModuleResources resources;

private:

	//Initialization
	bool CreateDevice();
	bool CreateCommandQueue();
	bool CreateSwapChain();
	bool CreateRenderTargetViews();
	bool CreateDepthStencil();
	bool CreateCommandObjects();
	bool CreateSynchronization();
	bool ResizeSwapChainIfNeeded();

	// Rendering
	void BeginRender();
	void EndRender();
	
	// Synchronization
	void WaitForFence(UINT64 fenceValues);
};
