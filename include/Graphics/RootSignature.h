#pragma once

namespace GEM {
    /// @brief The description of a root signature
    /// @ingroup Graphics
    /// @ingroup Compute
    /// @ingroup Raytracing
    struct RootSignatureDesc{
        std::vector<D3D12_ROOT_PARAMETER> parameters;
        std::vector<D3D12_STATIC_SAMPLER_DESC> samplers;
        D3D12_ROOT_SIGNATURE_FLAGS flags;
        std::wstring name;
    };

    /// @brief A class encapsulating all root signatures
    /// @ingroup Graphics
    /// @ingroup Compute
    /// @ingroup Raytracing
    class RootSignature {
    public:
    
        /// @brief Gets the underlying root signature
        /// @return A raw pointer to the root signautre
        ID3D12RootSignature* Get() const {
            return mSignature.Get();
        }

        /// @brief Gets the local args size
        /// @return The size
        /// @note used by DXR
        UINT GetLocalArgsSize() const {
            return mLocalArgsSize;
        }
    
    private:
        RootSignature(Microsoft::WRL::ComPtr<ID3D12RootSignature>&& signature) : mSignature(std::move(signature)) {}
        
        UINT mLocalArgsSize = 0;

        Microsoft::WRL::ComPtr<ID3D12RootSignature> mSignature;
        friend class ResourceFactory;
    };
}