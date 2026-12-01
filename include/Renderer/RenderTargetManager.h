#pragma once

#include "Graphics/GPUResource.h"

#include <array>
#include <string>
#include <string_view>
#include <unordered_map>

namespace GEM{
    class GraphicsContext;

    /// @brief A class used to manager render targets
    /// @note The renderer automaticlaly makes this
    /// @ingroup Rendering
    class GEM_API RenderTargetManager {
    public:
        /// @brief The constructor to be used
        /// @param context The graphics context the manager uses
        explicit RenderTargetManager(GraphicsContext& context);

        /// @brief Resizes the render targets
        /// @param width The new width
        /// @param height THe new height
        void Resize(UINT width, UINT height);

        /// @brief Gets the swapchains width 
        /// @return The width
        UINT GetWidth() const {
            return mWidth;
        }

        /// @brief Gets the swapchains height 
        /// @return The height
        UINT GetHeight() const {
            return mHeight;
        }

        /// @brief Used to create a new render target
        /// @param name The name of the render target
        /// @param format The image format to use
        /// @param width The intial width of the image
        /// @param height The initial height of image
        /// @param clearColour The clear colour to use (defaults to black)
        /// @param scale The percentage of the swapchain the render target should be (defualts to 1)
        /// @return A reference to the render target
        /// @ingroup Images
        RenderTarget& CreateRenderTarget(
            std::wstring name,
            DXGI_FORMAT format,
            UINT width,
            UINT height,
            const std::array<float, 4>& clearColour = {0.0f, 0.0f, 0.0f, 1.0f},
            const float& scale = 1.f
        );
        /// @brief Used to create a new depth target
        /// @param name The name of the depth target
        /// @param width The intial width of the image
        /// @param height The initial height of image
        /// @return A reference to the depth target
        /// @ingroup Images
        DepthTarget& CreateDepthTarget(std::wstring name, UINT width, UINT height);

        /// @brief Gets a render target from the name
        /// @param name The name to get
        /// @return A raw pointer to the render target
        RenderTarget* GetRenderTarget(std::wstring_view name);
        /// @brief Gets a depth target from the name
        /// @param name The name to get
        /// @return A raw pointer to the depth target
        DepthTarget* GetDepthTarget(std::wstring_view name);

        /// @brief Gets a render target from the name
        /// @param name The name to get
        /// @return A raw pointer to the render target
        /// @note the same but const
        const RenderTarget* GetRenderTarget(std::wstring_view name) const;
        /// @brief Gets a depth target from the name
        /// @param name The name to get
        /// @return A raw pointer to the depth target
        /// @note the same but const
        const DepthTarget* GetDepthTarget(std::wstring_view name) const;

    private:
        static constexpr UINT sMaxRenderTargets = 16;
        static constexpr UINT sMaxDepthTargets = 8;

        UINT AcquireRTVSlot();
        UINT AcquireDSVSlot();
        UINT AcquireSRVSlot();

        D3D12_CPU_DESCRIPTOR_HANDLE GetRTVHandle(UINT slot) const;
        D3D12_CPU_DESCRIPTOR_HANDLE GetDSVHandle(UINT slot) const;
        D3D12_CPU_DESCRIPTOR_HANDLE GetSRVCPUHandle(UINT slot) const;
        D3D12_GPU_DESCRIPTOR_HANDLE GetSRVGPUHandle(UINT slot) const;
        D3D12_CPU_DESCRIPTOR_HANDLE GetUAVCPUHandle(UINT slot) const;
        D3D12_GPU_DESCRIPTOR_HANDLE GetUAVGPUHandle(UINT slot) const;

        Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> mRTVHeap;
        Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> mDSVHeap;

        UINT mRTVDescriptorSize = 0;
        UINT mDSVDescriptorSize = 0;
        UINT mNextRTVSlot = 0;
        UINT mNextDSVSlot = 0;
        UINT mWidth = 1280;
        UINT mHeight = 720;

        std::unordered_map<std::wstring, RenderTarget> mRenderTargets;
        std::unordered_map<std::wstring, DepthTarget> mDepthTargets;

        GraphicsContext& mContext;
    };
}
