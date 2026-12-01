#pragma once

#include "Graphics/GraphicsPipeline.h"
#include "Graphics/ComputePipeline.h"
#include "Graphics/GPUResource.h"
#include "Graphics/DXR/AccelerationStructs.h"
#include "Graphics/DXR/RaytracingPipeline.h"

namespace GEM {
    class GraphicsContext;

    /// @brief These are the commands used for issueing commands to the graphics card
    /// @note This all use the graphics context under the hood
    /// @ingroup Core
    class GEM_API GraphicsCommands{
    public:
        /// @brief This is used to register the instance of the graphic context
        /// @param context The context to register
        static void RegisterContext(GraphicsContext* context);

        /// @brief Executes the lambda and then stalls the GPU uuntil its finished
        /// @param record The commands to execute
        static void ExecuteImmediate(const std::function<void(ID3D12GraphicsCommandList4*)>& record);

        /// @brief Prepares the frame to be renderered
        /// @ingroup Graphics
        /// @ingroup Rendering
        static void BeginFrame();

        /// @brief Gets the command list currently recording the frame.
        /// @return A raw pointer to the command list
        static ID3D12GraphicsCommandList4* GetCommandList();

        /// @brief Ends the frame and presents
        /// @ingroup Graphics
        /// @ingroup Rendering
        static void EndFrame();

        /// @name Dispatches
        /// @{
        
        /// @brief Draws a mesh without indicies
        /// @param vertexCount the number of verticies
        /// @param instanceCount the number of instances to draw
        /// @param firstVertex where the first vertex is
        /// @param firstInstance where the first instance is
        /// @ingroup Graphics
        static void Draw(const int& vertexCount, const int& instanceCount, const int& firstVertex, const int& firstInstance);

        /// @brief Draws a mesh with indicies
        /// @param indexCount the number of indicies
        /// @param instanceCount the number of instances to draw
        /// @param firstIndex where the first index is
        /// @param firstVertex where the first vertex is
        /// @param firstInstance where the first instance is
        /// @ingroup Graphics
        static void DrawIndexed(const int& indexCount, const int& instanceCount, const int& firstIndex, const int& firstVertex, const int& firstInstance);

        /// @brief Dispatches a compute call
        /// @param countX The number of X threads
        /// @param countY The number of Y threads
        /// @param countZ The number of Z threads
        /// @ingroup Compute
        static void DispatchCompute(const UINT& countX, const UINT& countY, const UINT& countZ);

        /// @brief Dispatches a DXR ray call
        /// @param shaderTable The shader table to use
        /// @param width The width of the output image
        /// @param height The height of the output image 
        /// @ingroup Raytracing
        static void DispatchRays(ShaderTable& shaderTable, UINT width, UINT height);

        /// @}

        /// @name Resource binding
        /// @{

        /// @brief Binds the viewport
        /// @param x1 intial X
        /// @param y1 inital Y
        /// @param x2 Extent X
        /// @param y2 Extent Y
        /// @param minDepth the minimum depth
        /// @param maxDepth the max depth
        /// @ingroup Graphics
        static void BindViewport(const float& x1, const float& y1, const float& x2, const float& y2, const float& minDepth, const float& maxDepth);
        
        /// @brief Binds the scissor rect
        /// @param x1 intial X
        /// @param y1 inital Y
        /// @param x2 Extent X
        /// @param y2 Extent Y
        /// @ingroup Graphics
        static void BindScissorRect(const int& x1, const int& y1, const int& x2, const int& y2);
        
        /// @brief Binds the vertex buffer to be drawn from
        /// @param buffer The buffer to bind
        /// @ingroup Graphics
        static void BindVertexBuffer(const VertexBuffer& buffer);
        
        /// @brief Binds the index buffer to be drawn from
        /// @param buffer The buffer to bind
        /// @ingroup Graphics
        static void BindIndexBuffer(const IndexBuffer& buffer);

        /// @brief This binds pipeline to the current render pass
        /// @param pipeline The pipeline to bind
        /// @note also binds the root signature
        /// @ingroup Graphics
        static void BindGraphicsPipeline(GraphicsPipeline& pipeline);

        /// @brief Binds a compute pipeline to the current render call
        /// @param pipeline The pipeline to bind 
        /// @note also binds the root signature
        /// @ingroup Compute
        static void BindComputePipeline(ComputePipeline& pipeline);

        /// @brief Binds a Raytracing pipeline to the current render call
        /// @param pipeline The pipeline to bind 
        /// @note also binds the root signature
        /// @ingroup Raytracing
        static void BindRaytracingPipeline(RaytracingPipeline& pipeline);

        /// @brief binds a graphics shader resource view
        /// @param rootParameterIndex The root parameter index to bind to
        /// @param descriptor The handle to bind
        /// @ingroup Graphics
        static void BindSRV(UINT rootParameterIndex, D3D12_GPU_DESCRIPTOR_HANDLE descriptor);

        /// @brief binds a compute shader resource view
        /// @param rootParameterIndex The root parameter index to bind to
        /// @param descriptor The handle to bind
        /// @ingroup Compute
        /// @ingroup Raytracing
        static void BindComputeSRV(UINT rootParameterIndex, D3D12_GPU_DESCRIPTOR_HANDLE descriptor);

        /// @brief Binds a compute unordered access view
        /// @param rootParameterIndex Th root paramter index to bind
        /// @param address The address of the resource to bind
        /// @ingroup Compute
        /// @ingroup Raytracing
        static void BindUAV(UINT rootParameterIndex, D3D12_GPU_VIRTUAL_ADDRESS address);

        /// @brief Binds a compute unordered access view
        /// @param rootParameterIndex Th root paramter index to bind
        /// @param descriptor The handle of the resource to bind
        /// @ingroup Compute
        /// @ingroup Raytracing
        static void BindUAV(UINT rootParameterIndex, D3D12_GPU_DESCRIPTOR_HANDLE descriptor);

        /// @brief Binds a graphics constant bufer
        /// @param index the root parameter index to bind to
        /// @param address The address to bind
        /// @ingroup Graphics
        static void SetGraphicsConstantBufferView(const UINT& index, D3D12_GPU_VIRTUAL_ADDRESS address);

        /// @brief Binds a compute constant bufer
        /// @param index the root parameter index to bind to
        /// @param address The address to bind
        /// @ingroup Compute
        /// @ingroup Raytracing
        static void SetComputeConstantBufferView(const UINT& index, D3D12_GPU_VIRTUAL_ADDRESS address);

        /// @brief Binds render and depth targets
        /// @param renderTargets a span of pointers to the render targets
        /// @param depthTarget The depth target to bind
        /// @ingroup Graphics
        static void BindRenderTargets(std::span<RenderTarget*> renderTargets = {}, DepthTarget* depthTarget = nullptr);

        /// @}

        /// @name Resource Transitions
        /// @{

        /// @brief Transition a render targets resource state
        /// @param renderTarget the target to transition
        /// @param before the current state
        /// @param after the desired state
        static void TransitionRTV(RenderTarget& renderTarget, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after);

        /// @brief Transition a depth targets resource state
        /// @param depthTarget the target to transition
        /// @param before the current state
        /// @param after the desired state
        static void TransitionDSV(DepthTarget& depthTarget, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after);

        /// @brief Transition a buffers resource state
        /// @param bufferTarget the target to transition
        /// @param before the current state
        /// @param after the desired state
        static void TransitionBuffer(GPUBuffer& bufferTarget, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after);

        /// @}

        /// @name Resource clearing
        /// @{

        /// @brief Clears a render targets image
        /// @param renderTarget the target to clear
        /// @param clearColour the colour to clear to
        /// @ingroup Graphics
        static void ClearRenderTarget(RenderTarget& renderTarget,const float clearColour[4]);

        /// @brief Used to clear the swap chain
        /// @param clearColour the colour to clear to
        /// @ingroup Graphics
        static void ClearSwapchainImage(const float clearColour[4]);

        /// @brief Clears a depth stencil
        /// @param depthTarget the target to clear
        /// @param clearFlags Any flags to use 
        /// @param depth the depth to clear things to
        /// @param stencil A stencil mask
        /// @ingroup Graphics
        static void ClearDepthStencil(DepthTarget& depthTarget, D3D12_CLEAR_FLAGS clearFlags = D3D12_CLEAR_FLAG_DEPTH, float depth = 1.0f, UINT8 stencil = 0);

        /// @}

        /// @name Graphics Debugging tools
        /// @{

        /// @brief Used to add labels to graphics debuggers
        /// @param colour The colour of the label
        /// @param string What the label should say
        static void BeginLabel(uint32_t colour, std::string string);

        /// @brief Ends the previous label
        static void EndLabel();
        /// @}

        /// @name Raytracing acceleration structure rebuilding
        /// @{

        /// @brief Rebuilds a BLAS
        /// @param blas the BLAS to rebuild
        /// @ingroup Raytracing
        static void RebuildBLAS(BLAS& blas);

        /// @brief Rebuilds a TLAS
        /// @param tlas the TLAS to rebuild
        /// @ingroup Raytracing
        static void RebuildTLAS(TLAS& tlas);

        /// @}

        /// @brief Copies data to a buffer
        /// @param buffer the buffer to copy to
        /// @param data The data to copy
        /// @param size The amount of data
        static void CopyDataToBuffer(ID3D12Resource* buffer, void* data, size_t size);

    private:
        static GraphicsContext* sContextPtr;
    };
}
