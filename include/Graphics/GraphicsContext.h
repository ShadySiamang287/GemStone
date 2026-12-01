#pragma once

#include "Core/Window.h"

namespace GEM{
    /// @brief This class encapsulates the DirectX12 objects 
    /// @ingroup Core
    class GEM_API GraphicsContext{
    public:
        /// @brief Initialises the objects
        /// @param window The window being renderered too 
        GraphicsContext(Window* window);

        /// @brief This is needed since the fence needs to empty before the objects are destroyed.
        ~GraphicsContext();

        /// @brief Handles DRED for when the device is removed
        /// @note only triggers on a page fault
        void DeviceRemoved();

        /// @brief Gets the dx12 device
        /// @return A raw pointer to the dx12 device
        ID3D12Device* GetDevice() const {
            return mDevice.Get();
        }

        /// @brief Gets the command queue
        /// @return A raw pinter to the command queue
        ID3D12CommandQueue* GetCommandQueue() const {
            return mCommandQueue.Get();
        }

        /// @brief Gets the command list
        /// @return A raw pointer to the command list
        ID3D12GraphicsCommandList4* GetCommandList() const {
            return mCommandList.Get();
        }

        /// @brief Gets the SRV heap
        /// @return A raw pointer to the SRV heap
        ID3D12DescriptorHeap* GetSRVHeap() const {
            return mSRVHeap.Get();
        }

        /// @brief Gets CPU handle ImGui uses in the SRV heap
        /// @return THe handle
        D3D12_CPU_DESCRIPTOR_HANDLE GetImGuiSRVCPUHandle() const;

        /// @brief Gets GPU handle ImGui uses in the SRV heap
        /// @return THe handle
        D3D12_GPU_DESCRIPTOR_HANDLE GetImGuiSRVGPUHandle() const;

        /// @brief Gets the swapchain the width
        /// @return The width
        UINT GetWidth() const {
            return mWidth;
        }

        /// @brief Gets the swapchain the height
        /// @return The height
        UINT GetHeight() const {
            return mHeight;
        }

        /// @brief Resizes the swap chain
        /// @param width The new width
        /// @param height The new height
        void Resize(UINT width, UINT height);

        /// @brief Allocates a new SRV slot
        /// @return The slot
        UINT AllocateSRVSlot();

        /// @brief Gets the CPU SRV handle of a slot
        /// @param slot the slot to get the handle of
        /// @return The handle
        D3D12_CPU_DESCRIPTOR_HANDLE GetSRVCPUHandle(UINT slot) const;

        /// @brief Gets the GPU SRV handle of a slot
        /// @param slot the slot to get the handle of
        /// @return The handle
        D3D12_GPU_DESCRIPTOR_HANDLE GetSRVGPUHandle(UINT slot) const;

        /// @brief Gets the CPU UAV handle of a slot
        /// @param slot the slot to get the handle of
        /// @return The handle
        D3D12_CPU_DESCRIPTOR_HANDLE GetUAVCPUHandle(UINT slot) const;

        /// @brief Gets the GPU UAV handle of a slot
        /// @param slot the slot to get the handle of
        /// @return The handle
        D3D12_GPU_DESCRIPTOR_HANDLE GetUAVGPUHandle(UINT slot) const;

    private:
        void CreateFactory();
        void CreateAdaptor();
        void CreateDevice();
        void CreateAllocator();
        void CreateCommandObjects();
        void CreateFence();
        void CreateSwapchain(HWND window, uint32_t width, uint32_t height);
        void CreateSwapchainRenderTargets();
        void CreateSRVHeap();
        void WaitForGpu();

		Microsoft::WRL::ComPtr<IDXGIFactory6> mFactory;
		Microsoft::WRL::ComPtr<IDXGIAdapter4> mAdapter;
		Microsoft::WRL::ComPtr<ID3D12Device5> mDevice;

        D3D12MA::Allocator* mAllocator = nullptr;

		Microsoft::WRL::ComPtr<ID3D12CommandQueue> mCommandQueue;
        Microsoft::WRL::ComPtr<ID3D12CommandAllocator>mCommandAllocator;
        Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList4> mCommandList;

        Microsoft::WRL::ComPtr<ID3D12Fence> mFence;

        static constexpr UINT sFrameCount = 2;
        static constexpr UINT sMaxSRVs = 36;
        static constexpr UINT sImGuiSRVSlot = sMaxSRVs - 1;
        Microsoft::WRL::ComPtr<IDXGISwapChain3> mSwapChain;
        Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> mRTVHeap;
        Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> mSRVHeap;
        std::array<Microsoft::WRL::ComPtr<ID3D12Resource>, sFrameCount> mRenderTargets;

        Microsoft::WRL::ComPtr<D3D12MA::Allocation> mUploadBuffer;
        size_t mUploadOffset = 0;

		HANDLE mFenceEvent = nullptr;
		UINT64 mFenceValue = 0;
        UINT mRTVDescriptorSize = 0;
        UINT mSRVDescriptorSize = 0;
        UINT mNextSRVSlot = 0;

        UINT mFrameIndex = 0;

        UINT mWidth = 1280;
        UINT mHeight = 720;

        friend class GraphicsCommands;
        friend class ResourceFactory;
        friend class RenderTargetManager;
   };
}
