#pragma once
#include "Module.h"
#include "ModuleResources.h"

class D3D12Module : public Module 
{
public:
	bool init() override;
	D3D12Module(HWND hwnd);
	void preRender() override;
	void render() override;
	void postRender() override;
	void WaitForFence(UINT64 fenceValues);
	bool cleanUp() override;

private:
	ComPtr<IDXGIFactory6> factory;
	ComPtr<IDXGIAdapter4> adapter;
	ComPtr<ID3D12Device5> device;
	HWND hwnd = nullptr;
	static constexpr UINT bufferCount = 2;
	ComPtr<ID3D12CommandQueue> commandQueue;
	ComPtr<ID3D12CommandAllocator> commandAllocators[bufferCount];
	ComPtr<ID3D12GraphicsCommandList> commandList;
	ComPtr<IDXGISwapChain3> swapChain;
	ComPtr<ID3D12Resource> backBuffers[bufferCount];
	ComPtr<ID3D12DescriptorHeap> rtvHeap;
	UINT rtvDescriptorSize = 0; // Size of the RTV descriptor

	ComPtr<ID3D12Resource> depthBuffer;
	ComPtr<ID3D12DescriptorHeap> dsvHeap;
	UINT dsvDescriptorSize = 0;

	ComPtr<ID3D12Fence> fence;
	UINT64 fenceValue = 0;
	UINT64 _fenceValues[bufferCount] = { 0 }; // Array to hold fence values for each buffer
	HANDLE fenceEvent = nullptr;
	UINT currentIndex = 0; // Current back buffer index

	ModuleResources resources;

protected:
	virtual void renderExercise() = 0; // Pure virtual function to be implemented by derived classes
	ID3D12Device5* getDevice() const
	{
		return device.Get();
	}

	ID3D12GraphicsCommandList* getCommandList() const
	{
		return commandList.Get();
	}

	HWND getWindowHandle() const
	{
		return hwnd;
	}
	
	void Flush();

	ID3D12CommandQueue* getCommandQueue() const
	{
		return commandQueue.Get();
	}

	void beginResourceCommands();
	void executeResourceCommands();

	ModuleResources& getResources()
	{
		return resources;
	}

	void getWindowSize(UINT& width, UINT& height) const
	{
		DXGI_SWAP_CHAIN_DESC desc = {};
		swapChain->GetDesc(&desc);

		width = desc.BufferDesc.Width;
		height = desc.BufferDesc.Height;
	}
	
};
