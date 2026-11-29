#pragma once

#include "Graphics/GraphicsPipeline.h"
#include "Graphics/RootSignature.h"
#include "Graphics/GPUResource.h"

namespace GEM{
    /// @brief An assocation between local root signatures and exproted names
    struct LocalRootSigAssociation{
        std::shared_ptr<RootSignature> rootSignature;
        std::vector<std::wstring> exports;
    };
    
    /// @brief The description of raytacing pipelines
    struct RTPipelineDesc{
        std::vector<ShaderBytecode> libraryBytecodes;
        std::vector<D3D12_HIT_GROUP_DESC> hitGroups;
        std::shared_ptr<RootSignature> globalRootSig;
        std::vector<LocalRootSigAssociation> localRootSigs;
        UINT maxRecursionDepth = 1;
    };

    // uhh i have no idea what needs to go in here );
    #define MAX_ATMOS = 5
    /// @brief The largest payload size used by DXR
    struct HitPayload{
        float tHit;
        UINT instanceID;

        std::array<float, 5> atmosphereTNear;
        std::array<float, 5> atmosphereTFar;
        UINT seenMask;
    };

    /// @brief A class encapsulating raytracing pipelines
    class RaytracingPipeline{
    private:
        RaytracingPipeline() {}
        std::shared_ptr<RootSignature> mGlobalRootSig;
        std::vector<LocalRootSigAssociation> mLocalRootSigs;

        Microsoft::WRL::ComPtr<ID3D12StateObject> mStateObject;

        friend class ResourceFactory;
        friend class GraphicsCommands;
    };

    /// @brief A description of shader recoreds
    struct ShaderRecordDesc{
        std::wstring exportName;
        std::vector<uint8_t> localArgs;
    };
    
    /// @brief A struct used to create the shader tables
    struct TableLayout { 
        UINT offset = 0;
        UINT size = 0;
        UINT stride = 0;
        UINT count = 0;
    };

    /// @brief The description of shader tables
    struct ShaderTableDesc{
        RaytracingPipeline* pipeline;
        ShaderRecordDesc rayGen;
        std::vector<ShaderRecordDesc> missShaders;
        std::vector<ShaderRecordDesc> hitGroups;
    };

    /// @brief a class encapsulation shader tables
    class ShaderTable : public GPUBuffer{
    public:
        /// @brief Used to bind local and global root signatures
        /// @param desc The ray dispatch desc
        /// @warning the local root signatures are unfinished
        void FillDispatchDesc(D3D12_DISPATCH_RAYS_DESC& desc);
    private:
        ShaderTable() {}

        TableLayout mRayGen, mMiss, mHit;

        friend class ResourceFactory;
        friend class GraphicsCommands;
    };
}