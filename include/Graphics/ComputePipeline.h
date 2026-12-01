#pragma once

/// @defgroup Compute
/// @brief All the classes and functions related to compute

namespace GEM{
    /// @brief The class encapsulating compute pipelines
    /// @ingroup Compute
    class GEM_API ComputePipeline {
    private:
        ComputePipeline() {};
        Microsoft::WRL::ComPtr<ID3D12RootSignature> mRootSignature;
        Microsoft::WRL::ComPtr<ID3D12PipelineState> mPipelineState;
    
        friend class GraphicsCommands;
        friend class ResourceFactory;
    };
}