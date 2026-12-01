#pragma once

#include "Graphics/GraphicsContext.h"
#include "Graphics/GraphicsPipeline.h"
#include "Graphics/ComputePipeline.h"
#include "Graphics/RootSignature.h"
#include "Graphics/RenderingStructs.h"
#include "Graphics/GPUResource.h"
#include "Graphics/GraphicsCommands.h"
#include "Graphics/DXR/AccelerationStructs.h"
#include "Graphics/Model.h"
#include "Graphics/DXR/RaytracingPipeline.h"

#define CHECK_CONTEXT(OUTPUT)     \
    if (!sContextPtr) {  \
        std::cerr << "Graphics Context not Registered to command list" << std::endl;\
        return (OUTPUT);\
    }\

namespace GEM{
    class GraphicsContext;

    /// @brief The information to create an image texture
    /// @ingroup Core
    struct ImageCreateInfo{
        std::wstring debugName;
        void* data;
        std::uint16_t width;
        std::uint16_t height;
        std::uint8_t mipLevels = 1;
        DXGI_FORMAT imageFormat;
    };

    /// @brief This is the resource factory used to create graphics objects
    /// @note This all use the graphics context under the hood
    class GEM_API ResourceFactory{
    public:
        /// @brief This is used to register the instance of the graphic context
        /// @param context The context to register
        static void RegisterContext(GraphicsContext* context);

        /// @brief this creates a graphics pipeline
        /// @param desc The specifics of the pipeline created
        /// @return A unique ptr to the the graphics pipeline
        /// @ingroup Graphics
        static std::unique_ptr<GraphicsPipeline> CreateGraphicsPipeline(const GraphicsPipelineDescription& desc);
       
        /// @brief Creates a new compute pipeline
        /// @param rootSignature The root signature the pipeline uses
        /// @param shaderModule The bytecode of the shader to use
        /// @param name The debug name
        /// @return A unique pointer to the compute pipeline
        /// @ingroup Compute
        static std::unique_ptr<ComputePipeline> CreateComputePipeline(std::shared_ptr<const RootSignature> rootSignature, ShaderBytecode shaderModule, std::wstring name);

        /// @brief Creates a raytracing pipeline
        /// @param desc The description of the pipeline
        /// @return A unique pointer to the pipeline
        /// @ingroup Raytracing
        static std::unique_ptr<RaytracingPipeline> CreateRTPipeline(const RTPipelineDesc& desc);

        /// @brief This creates a root signature
        /// @param desc the description of the root signature
        /// @return a newly created root signature
        /// @ingroup Graphics
        /// @ingroup Compute
        /// @ingroup Raytracing
        static std::shared_ptr<RootSignature> CreateRootSignature(const RootSignatureDesc& desc);

        /// @brief Creates a vertex buffer
        /// @param verticies A span of verticies so any structure can be used
        /// @return The newly created vertex buffer
        /// @ingroup Buffers
        /// @ingroup Graphics
        static std::unique_ptr<VertexBuffer> CreateVertexBuffer(std::span<Vertex> verticies);
    
        /// @brief Creates an index buffer
        /// @param indicies a span uint32_t indicies so any structure can be used
        /// @return the newly created index buffer
        /// @ingroup Buffers
        /// @ingroup Graphics
        static std::unique_ptr<IndexBuffer> CreateIndexBuffer(std::span<uint32_t> indicies);
    
        /// @brief Creates a new constant buffer
        /// @tparam T The struct to base the buffer off of
        /// @return A unique ptr to the constant buffer
        /// @ingroup Buffers
        template <typename T>
        static std::unique_ptr<ConstantBuffer<T>> CreateConstantBuffer() {
            CHECK_CONTEXT(nullptr)

            auto buffer = std::unique_ptr<ConstantBuffer<T>>(new ConstantBuffer<T>());
            
            size_t bufferSize = (sizeof(T) + 16) & ~16;
            D3D12_RESOURCE_DESC resourceDesc = CD3DX12_RESOURCE_DESC::Buffer(bufferSize);
            
            D3D12MA::ALLOCATION_DESC defaultDesc {};
            defaultDesc.HeapType = D3D12_HEAP_TYPE_UPLOAD;

            THROW_IF_FAILED(
                sContextPtr->mAllocator->CreateResource(
                    &defaultDesc,
                    &resourceDesc,
                    D3D12_RESOURCE_STATE_GENERIC_READ,
                    nullptr,
                    buffer->mAllocation.ReleaseAndGetAddressOf(),
                    IID_NULL,
                    nullptr
                )
            );

            D3D12_RANGE noReadRange{0, 0};

            THROW_IF_FAILED(
                buffer->GetResource()->Map(
                    0, &noReadRange, &buffer->mMappedData
                )
            );

            return std::move(buffer);
        }

        /// @brief Creates a new constant buffer
        /// @tparam T The struct to base the buffer off of
        /// @tparam Capacity The capctiy of the buffer
        /// @param elements The intial contents
        /// @return A unique pointer to the buffer
        /// @ingroup Buffers
        template <typename T, size_t Capacity>
        static std::unique_ptr<StructuredBuffer<T, Capacity>>
        CreateStructuredBuffer(std::span<const T> elements) {
            CHECK_CONTEXT(nullptr)

            if (elements.size() > Capacity) {
                throw std::invalid_argument("Structured buffer data exceeds its capacity");
            }

            constexpr UINT stride = static_cast<UINT>(sizeof(T));
            constexpr UINT64 bufferSize = sizeof(T) * Capacity;

            auto buffer = std::unique_ptr<StructuredBuffer<T, Capacity>>(
                new StructuredBuffer<T, Capacity>()
            );

            D3D12_RESOURCE_DESC resourceDesc =
                CD3DX12_RESOURCE_DESC::Buffer(bufferSize);

            D3D12MA::ALLOCATION_DESC defaultDesc{};
            defaultDesc.HeapType = D3D12_HEAP_TYPE_DEFAULT;

            THROW_IF_FAILED(
                sContextPtr->mAllocator->CreateResource(
                    &defaultDesc,
                    &resourceDesc,
                    D3D12_RESOURCE_STATE_COMMON,
                    nullptr,
                    buffer->mAllocation.GetAddressOf(),
                    IID_NULL,
                    nullptr
                )
            );

            Microsoft::WRL::ComPtr<D3D12MA::Allocation> uploadAllocation;
            D3D12MA::ALLOCATION_DESC uploadDesc{};
            uploadDesc.HeapType = D3D12_HEAP_TYPE_UPLOAD;

            THROW_IF_FAILED(
                sContextPtr->mAllocator->CreateResource(
                    &uploadDesc,
                    &resourceDesc,
                    D3D12_RESOURCE_STATE_GENERIC_READ,
                    nullptr,
                    uploadAllocation.GetAddressOf(),
                    IID_NULL,
                    nullptr
                )
            );

            ID3D12Resource* destination = buffer->GetResource();
            ID3D12Resource* upload = uploadAllocation->GetResource();

            void* mappedData = nullptr;
            D3D12_RANGE readRange{ 0, 0 };

            THROW_IF_FAILED(upload->Map(0, &readRange, &mappedData));

            if (!elements.empty()) {
                std::memcpy(
                    mappedData,
                    elements.data(),
                    elements.size_bytes()
                );
            }

            upload->Unmap(0, nullptr);

            GraphicsCommands::ExecuteImmediate(
                [&](ID3D12GraphicsCommandList4* commandList) {
                    auto toCopyDest = CD3DX12_RESOURCE_BARRIER::Transition(
                        destination,
                        D3D12_RESOURCE_STATE_COMMON,
                        D3D12_RESOURCE_STATE_COPY_DEST
                    );
                    commandList->ResourceBarrier(1, &toCopyDest);

                    commandList->CopyBufferRegion(
                        destination,
                        0,
                        upload,
                        0,
                        bufferSize
                    );

                    auto toShaderResource = CD3DX12_RESOURCE_BARRIER::Transition(
                        destination,
                        D3D12_RESOURCE_STATE_COPY_DEST,
                        D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE
                    );
                    commandList->ResourceBarrier(1, &toShaderResource);
                }
            );

            buffer->mSize = bufferSize;
            buffer->mElementCount = static_cast<UINT>(Capacity);

            const UINT srvSlot = sContextPtr->AllocateSRVSlot();
            buffer->mSRVCPU = sContextPtr->GetSRVCPUHandle(srvSlot);
            buffer->mSRVGPU = sContextPtr->GetSRVGPUHandle(srvSlot);

            D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
            srvDesc.Format = DXGI_FORMAT_UNKNOWN;
            srvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
            srvDesc.Shader4ComponentMapping =
                D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
            srvDesc.Buffer.FirstElement = 0;
            srvDesc.Buffer.NumElements = buffer->mElementCount;
            srvDesc.Buffer.StructureByteStride = stride;
            srvDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;

            sContextPtr->mDevice->CreateShaderResourceView(
                destination,
                &srvDesc,
                buffer->mSRVCPU
            );

            buffer->mAllocation->SetName(L"Structured Buffer");
            return buffer;
        }
    
        /// @brief Creates an image texture from a loaded bytes
        /// @param desc The creation information of the texture
        /// @return A unique pointer to the texture
        /// @ingroup Images
        static std::unique_ptr<GPUTexture> CreateImageTexture(const ImageCreateInfo& desc);

        /// @brief Creates a new BLAS
        /// @param primitive The primtive to make it from
        /// @param name The debug name of the BLAS
        /// @param opaque is the mesh opaque
        /// @param startVertex The first vertex in the BLAS
        /// @param vertexCount The number of verticies in the BLAS
        /// @param startIndex The first index in the BLAS
        /// @param indexCount The number of indices
        /// @return A unique_ptr to the BLAS
        /// @ingroup Raytracing
        static std::unique_ptr<BLAS> CreateBLAS(const Primitive& primitive, std::wstring name, bool opaque, int startVertex, int vertexCount, int startIndex, int indexCount);
        
        /// @brief Creates the BLAS with procedural geometry
        /// @param aabb The AABB to use
        /// @param name The debug name of the BLAS
        /// @param opaque Is the geometry opaque
        /// @return A unique pointer to the procedural BLAS
        /// @warning This is unfinished
        /// @ingroup Raytracing
        static std::unique_ptr<ProceduralBLAS> CreateProceduralBLAS(const D3D12_RAYTRACING_AABB& aabb, std::wstring name, bool opaque);
    
        /// @brief Creates a new TLAS
        /// @param maxInstances the maximum number of instances
        /// @return A unique pointer to the TLAS
        /// @ingroup Raytracing
        static std::unique_ptr<TLAS> CreateTLAS(UINT maxInstances); 

        /// @brief Creates a new shader table used by DXR
        /// @param desc The description of the Shader Table
        /// @return A unique pointer to the shader table
        /// @ingroup Raytracing
        static std::unique_ptr<ShaderTable> CreateShaderTable(const ShaderTableDesc& desc);

    private:
        static UINT ComputeLocalArgsSize(const std::vector<D3D12_ROOT_PARAMETER>& params);
        static UINT ComputeLocalArgsSize(const RaytracingPipeline& pipeline, const std::wstring& exportName);

        static GraphicsContext* sContextPtr;
    };
}
