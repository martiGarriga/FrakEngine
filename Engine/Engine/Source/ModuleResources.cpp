#include "Globals.h"
#include "ModuleResources.h"
#include <DirectXTex.h>
#include <filesystem>
#include <cassert>
#include <vector>

void ModuleResources::init(ID3D12Device* device,ID3D12GraphicsCommandList* commandList)
{
    this->device = device;
    this->commandList = commandList;
}

void ModuleResources::CreateUploadBuffer(UINT64 bufferSize,const void* cpuData,UINT64 dataSize,ComPtr<ID3D12Resource>& buffer)
{
    D3D12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(bufferSize);
    CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_UPLOAD);

    device->CreateCommittedResource(
        &heapProps,
        D3D12_HEAP_FLAG_NONE,
        &desc,
        D3D12_RESOURCE_STATE_GENERIC_READ,
        nullptr,
        IID_PPV_ARGS(&buffer)
    );

    BYTE* pData = nullptr;
    CD3DX12_RANGE readRange(0, 0);

    buffer->Map(0, &readRange, reinterpret_cast<void**>(&pData));
    memcpy(pData, cpuData, dataSize);
    buffer->Unmap(0, nullptr);
}

void ModuleResources::CreateDefaultBuffer(UINT64 bufferSize,const void* cpuData,UINT64 dataSize,ComPtr<ID3D12Resource>& buffer)
{
    auto defaultHeap = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
    auto bufferDesc = CD3DX12_RESOURCE_DESC::Buffer(bufferSize);

    HRESULT hr = device->CreateCommittedResource(&defaultHeap,D3D12_HEAP_FLAG_NONE,&bufferDesc,D3D12_RESOURCE_STATE_COMMON,nullptr,IID_PPV_ARGS(&buffer)); 

    if (FAILED(hr))
    {
        OutputDebugStringA("Failed to create DEFAULT buffer\n");
        return;
    }

    auto uploadHeap = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD);
    device->CreateCommittedResource(
        &uploadHeap,D3D12_HEAP_FLAG_NONE,&bufferDesc,D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(&stagingBuffer));

    BYTE* pData = nullptr;
    CD3DX12_RANGE readRange(0, 0);

    stagingBuffer->Map(0, &readRange, reinterpret_cast<void**>(&pData));
    memcpy(pData, cpuData, dataSize);
    stagingBuffer->Unmap(0, nullptr);

    commandList->CopyResource(buffer.Get(), stagingBuffer.Get());

}

bool ModuleResources::createTextureFromFile(const wchar_t* filePath,ComPtr<ID3D12Resource>& textureResource,ComPtr<ID3D12Resource>& uploadBuffer)
{
    DirectX::ScratchImage image;

    std::wstring ext = std::filesystem::path(filePath).extension();

    HRESULT hr;

    if (_wcsicmp(ext.c_str(), L".dds") == 0)
        hr = LoadFromDDSFile(filePath, DDS_FLAGS_NONE, nullptr, image);
    else if (_wcsicmp(ext.c_str(), L".tga") == 0)
        hr = LoadFromTGAFile(filePath, nullptr, image);
    else
        hr = LoadFromWICFile(filePath, WIC_FLAGS_NONE, nullptr, image);

    if (FAILED(hr))
        return false;

    if (image.GetMetadata().mipLevels == 1 &&
        !DirectX::IsCompressed(image.GetMetadata().format))
    {
        DirectX::ScratchImage mipChain;

        if (SUCCEEDED(DirectX::GenerateMipMaps(
            image.GetImages(),
            image.GetImageCount(),
            image.GetMetadata(),
            DirectX::TEX_FILTER_DEFAULT,
            0,
            mipChain)))
        {
            image = std::move(mipChain);
        }
    }

    const DirectX::TexMetadata& metaData = image.GetMetadata();

    D3D12_RESOURCE_DESC textureDesc = CD3DX12_RESOURCE_DESC::Tex2D(
        metaData.format,
        UINT64(metaData.width),
        UINT(metaData.height),
        UINT16(metaData.arraySize),
        UINT16(metaData.mipLevels)
    );

	CD3DX12_HEAP_PROPERTIES defaultHeapProps(D3D12_HEAP_TYPE_DEFAULT);

    HRESULT hrCreate = device->CreateCommittedResource(
        &defaultHeapProps,
        D3D12_HEAP_FLAG_NONE,
        &textureDesc,
        D3D12_RESOURCE_STATE_COPY_DEST,
        nullptr,
        IID_PPV_ARGS(&textureResource)
    );

    if (FAILED(hrCreate))
        return false;

    // 5. Calculate upload buffer size
    UINT64 uploadBufferSize = GetRequiredIntermediateSize(textureResource.Get(),0,UINT(image.GetImageCount()));

    // 6. Create UPLOAD buffer
    D3D12_RESOURCE_DESC uploadDesc = CD3DX12_RESOURCE_DESC::Buffer(uploadBufferSize);

	CD3DX12_HEAP_PROPERTIES uploadHeapProps(D3D12_HEAP_TYPE_UPLOAD);

    HRESULT hrUpload = device->CreateCommittedResource(
        &uploadHeapProps,
        D3D12_HEAP_FLAG_NONE,
        &uploadDesc,
        D3D12_RESOURCE_STATE_GENERIC_READ,
        nullptr,
        IID_PPV_ARGS(&uploadBuffer)
    );

    if (FAILED(hrUpload))
        return false;

    // 7. Prepare subresources
    std::vector<D3D12_SUBRESOURCE_DATA> subresources;

    for (size_t item = 0; item < metaData.arraySize; ++item)
    {
        for (size_t level = 0; level < metaData.mipLevels; ++level)
        {
            const DirectX::Image* img = image.GetImage(level, item, 0);

            if (!img)
                return false;

            D3D12_SUBRESOURCE_DATA subresource = {};

            subresource.pData = img->pixels;
            subresource.RowPitch = img->rowPitch;
            subresource.SlicePitch = img->slicePitch;

            subresources.push_back(subresource);
        }
    }

    // 8. Upload texture data

    UpdateSubresources(
        commandList,
        textureResource.Get(),
        uploadBuffer.Get(),
        0,
        0,
        static_cast<UINT>(subresources.size()),
        subresources.data()
    );


    // 9. Transition texture to PIXEL_SHADER_RESOURCE

    auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(
        textureResource.Get(),
        D3D12_RESOURCE_STATE_COPY_DEST,
        D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE
    );

    commandList->ResourceBarrier(1, &barrier);


    return true;
}