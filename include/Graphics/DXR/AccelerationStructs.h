#pragma once

#include "Graphics/GPUResource.h"
#include "Graphics/Model.h"

namespace GEM{
    /// @brief The class encapsulating BLAS
    /// @ingroup Raytracing
    /// @ingroup Resources
    class GEM_API BLAS : public GPUResource{
    protected:
        BLAS() {}
        std::vector<D3D12_RAYTRACING_GEOMETRY_DESC> mGeometries;
        std::vector<const Primitive*> mPrimitives;

        Microsoft::WRL::ComPtr<D3D12MA::Allocation> mScratchAllocation;
        UINT64 mScratchSize = 0;
        
        std::wstring mName;

        friend class ResourceFactory;
        friend class GraphicsCommands;
        friend class TLAS;
    };

    /// @brief he class encapsulating a procedural BLAS
    /// @ingroup Raytracing
    class GEM_API ProceduralBLAS : public BLAS{
        ProceduralBLAS() {}

        Microsoft::WRL::ComPtr<D3D12MA::Allocation> mAABBAllocation;

        friend class ResourceFactory;
        friend class GraphicsCommands;
        friend class TLAS;
    };

    /// @brief The class encapsulating a TLAS
    /// @ingroup Raytracing
    /// @ingroup Resources
    class GEM_API TLAS : public GPUResource{
    public:
        ~TLAS();

        /// @brief Addes a new instances to the TLAS
        /// @param targetBlas The BLAS to use
        /// @param instanceID its instance ID
        /// @param hitContribution Its hit group
        /// @param mask A mask it uses
        /// @param transform The transforms
        void AddInstance(BLAS& targetBlas, UINT instanceID, UINT hitContribution, UINT mask, glm::mat4x3 transform);
        
        /// @brief Clears the isntances from the TLAS
        void Clear();

        /// @brief Gets the CPU handle of its SRV
        /// @return its handle
        D3D12_CPU_DESCRIPTOR_HANDLE GetSRVCPU() const noexcept {
            return mSRVCPU;
        }

        /// @brief Gets the GPU handle of its SRV
        /// @return its handle
        D3D12_GPU_DESCRIPTOR_HANDLE GetSRV() const noexcept {
            return mSRVGPU;
        }

    private:
        TLAS() {}

        D3D12_CPU_DESCRIPTOR_HANDLE mSRVCPU{};
        D3D12_GPU_DESCRIPTOR_HANDLE mSRVGPU{};

        std::vector<D3D12_RAYTRACING_INSTANCE_DESC> mInstanceDescs;
        std::vector<BLAS*> mBLASes;
        UINT mCapacity = 0;

        UINT64 mScratchSize = 0;
        Microsoft::WRL::ComPtr<D3D12MA::Allocation> mScratchAllocation;
        Microsoft::WRL::ComPtr<D3D12MA::Allocation> mInstanceAllocation; // upload heap
        void* mInstanceMapped = nullptr;

        friend class ResourceFactory;
        friend class GraphicsCommands;
    };
}