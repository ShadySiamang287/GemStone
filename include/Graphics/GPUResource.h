#pragma once

/// @defgroup Resources GPU Resources
/// @brief All the classes and functions related 
/// @details These classes all inherit from GPU Resource which owns the underlying allocation

/// @defgroup Images
/// @ingroup Resources
/// @details All the resources that stores images

/// @defgroup Buffers
/// @ingroup Resources
/// @details All the types of buffers

namespace GEM{
    /// @brief The fundamental gpu resource without any type
    /// @ingroup Resources
    class GPUResource{
    public:
        /// @brief Gets the underlyings resource of the D3D12MA allocator
        /// @return A pointer to the resource
        ID3D12Resource* GetResource() const {
            if (mAllocation) {
                return mAllocation->GetResource();
            }
            return nullptr;
        }

        /// @brief Used to reset the allocation
        void Reset() {
            mAllocation.Reset();
        }

    protected:
        Microsoft::WRL::ComPtr<D3D12MA::Allocation> mAllocation;

        friend class ResourceFactory;
        friend class RenderTargetManager;
    };

    /// @brief A generic type of buffer
    /// @ingroup Resources
    /// @ingroup Buffers
    class GPUBuffer : public GPUResource{
    public:
        /// @brief  Gets the size of a buffer
        /// @return The size of the allocation in bytes
        uint64_t GetSize() const {
            return mSize;
        }
    protected:
        uint64_t mSize = 0;
    };

    /// @brief A vertex buffer
    /// @ingroup Resources
    /// @ingroup Buffers
    class VertexBuffer : public GPUBuffer{
    public:
        /// @brief Returns the view of the vertex buffer
        /// @return The buffer's pre created view
        const D3D12_VERTEX_BUFFER_VIEW& GetView() const {
            return mView;
        }

        /// @brief The buffer stores the number of verticies
        /// @return The vertex count 
        uint32_t GetVertexCount() const {
            return mVertexCount;
        }
    private:
        D3D12_VERTEX_BUFFER_VIEW mView{};
        uint32_t mVertexCount = 0;
        uint32_t mStride = 0;

        friend class ResourceFactory;
    };

    /// @brief The index buffer
    /// @ingroup Resources
    /// @ingroup Buffers
    class IndexBuffer : public GPUBuffer {
    public:
        /// @brief Returns the view of the index buffer
        /// @return The buffer's pre created view
        const D3D12_INDEX_BUFFER_VIEW& GetView() const {
            return mView;
        }

        /// @brief The buffer stores the number of indices
        /// @return The index count 
        uint32_t GetIndexCount() const {
            return mIndexCount;
        }
    private:
        D3D12_INDEX_BUFFER_VIEW mView{};
        uint32_t mIndexCount = 0;
        uint32_t mStride = 0;

        friend class ResourceFactory;
    };

    /// @brief An image texture
    /// @ingroup Images
    /// @ingroup Resources
    class GPUTexture : public GPUResource {
    public:
        /// @brief Gets the resource descrirption
        /// @return the description
        const D3D12_RESOURCE_DESC& GetDescription() const {
            return mDescription;
        }

        /// @brief Gets the current image format
        /// @return The format
        DXGI_FORMAT GetFormat() const {
            return mDescription.Format;
        }

        /// @brief Gets the width of the texture
        /// @return the width
        UINT GetWidth() const {
            return static_cast<UINT>(mDescription.Width);
        }

        /// @brief Gets the height of the texture
        /// @return the height
        UINT GetHeight() const {
            return mDescription.Height;
        }

        /// @brief Gets the current state used for resource transitions
        /// @return the current state
        D3D12_RESOURCE_STATES GetState() const {
            return mState;
        }

        /// @brief Gets the UAV handle of the texture
        /// @return The UAV handle
        D3D12_GPU_DESCRIPTOR_HANDLE GetUAV() const {
            return mUAVGPU;
        }

        /// @brief Gets the CPU handle for the texture
        /// @return The handle
        D3D12_CPU_DESCRIPTOR_HANDLE GetSRVCPU() const {
            return mSRVCPU;
        }

        /// @brief Gets the GPU handle for the texture
        /// @return The handle
        D3D12_GPU_DESCRIPTOR_HANDLE GetSRV() const {
            return mSRVGPU;
        }

    protected:
        D3D12_RESOURCE_DESC mDescription{};
        D3D12_RESOURCE_STATES mState = D3D12_RESOURCE_STATE_COMMON;
        D3D12_GPU_DESCRIPTOR_HANDLE mUAVGPU{};
        D3D12_CPU_DESCRIPTOR_HANDLE mUAVCPU{};
        D3D12_CPU_DESCRIPTOR_HANDLE mSRVCPU{};
        D3D12_GPU_DESCRIPTOR_HANDLE mSRVGPU{};

        friend class ResourceFactory;
        friend class RenderTargetManager;
        friend class GraphicsCommands;
    };

    /// @brief A render target
    /// @ingroup Images
    /// @ingroup Resources
    class RenderTarget : public GPUTexture {
    public:
        /// @brief Gets the RTV handle for the texture
        /// @return The handle
        D3D12_CPU_DESCRIPTOR_HANDLE GetRTV() const {
            return mRTV;
        }

    private:
        D3D12_CPU_DESCRIPTOR_HANDLE mRTV{};

        D3D12_CLEAR_VALUE mClearValue{};

        float scale;

        friend class ResourceFactory;
        friend class RenderTargetManager;
    };

    /// @brief A depth stencil target 
    /// @ingroup Images
    class DepthTarget : public GPUTexture {
    public:
        /// @brief Gets the depth stencil handle
        /// @return The handle 
        D3D12_CPU_DESCRIPTOR_HANDLE GetDSV() const {
            return mDSV;
        }

    private:
        D3D12_CPU_DESCRIPTOR_HANDLE mDSV{};

        D3D12_CLEAR_VALUE mClearValue{};

        friend class ResourceFactory;
        friend class RenderTargetManager;
    };

    /// @brief A constant buffer
    /// @tparam T The struct used to define the size of the buffer
    /// @ingroup Resources
    /// @ingroup Buffers
    template <typename T>
    class ConstantBuffer : public GPUBuffer {
        static_assert(sizeof(T) < (64 * 1024));
    public:
        /// @brief The address of the constant buffer
        /// @return The address
        D3D12_GPU_VIRTUAL_ADDRESS GetAddress() const {
            return mAllocation->GetResource()->GetGPUVirtualAddress();
        }

        /// @brief Uploads data to the mapped data
        /// @param data The data to upload
        void Upload(const T& data){
            assert(mMappedData);

            std::memcpy(mMappedData, &data, sizeof(T));
        }
    private:
        void* mMappedData = nullptr;

        ConstantBuffer() = default;
        friend class ResourceFactory;
    };

    /// @brief A structured buffer
    /// @tparam T The type of the data to store
    /// @tparam Capacity The maximum capacity of the buffer
    /// @ingroup Resources
    /// @ingroup Buffers
    template <typename T, size_t Capacity>
    class StructuredBuffer : public GPUBuffer{
    public:
        static_assert(Capacity > 0);
        static_assert(std::is_trivially_copyable_v<T>);
        static_assert(sizeof(T) % 4 == 0);

        /// @brief Gets the capcaity fo the buffer
        /// @return The capcicty
        static constexpr size_t GetCapacity() noexcept {
            return Capacity;
        }

        /// @brief Gets the size of each slot in the buffer
        /// @return The sizeof(T)
        static constexpr UINT GetStride() noexcept {
            return static_cast<UINT>(sizeof(T));
        }

        /// @brief Gets the element count
        /// @return The count
        /// @note might be unused
        UINT GetElementCount() const noexcept {
            return mElementCount;
        }

        
        /// @brief Gets the CPU handle for the buffer
        /// @return The handle
        D3D12_CPU_DESCRIPTOR_HANDLE GetSRVCPU() const noexcept {
            return mSRVCPU;
        }

        /// @brief Gets the GPU handle for the buffer
        /// @return The handle
        D3D12_GPU_DESCRIPTOR_HANDLE GetSRV() const noexcept {
            return mSRVGPU;
        }

    private:
        D3D12_CPU_DESCRIPTOR_HANDLE mSRVCPU{};
        D3D12_GPU_DESCRIPTOR_HANDLE mSRVGPU{};

        UINT mElementCount = 0;

        friend class ResourceFactory;
    };
}
