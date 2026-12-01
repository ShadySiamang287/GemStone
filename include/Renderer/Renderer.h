#pragma once
#include "Graphics/GPUResource.h"
#include "Graphics/DXR/AccelerationStructs.h"
#include "Renderer/RenderTargetManager.h"
#include "Graphics/RenderingStructs.h"

#include "Renderer/RenderPasses/RenderPass.h"

/// @defgroup Rendering
/// @brief All the classes related to rendering

namespace GEM{
    class GraphicsContext;
    class ImGuiContext;
    class Scene;

    /// @brief The renderer that gets used for each frame
    /// @ingroup Rendering
    class GEM_API Renderer{
    public:
        /// @brief Used to construct the renderer
        /// @param context The graphics context it uses
        /// @param window The window to render to
        Renderer(GraphicsContext& context, HWND window);
        /// @brief A deconstuctur
        ~Renderer();

        /// @brief The render call at the highest level
        /// @param scene The scene to render
        void Render(Scene* scene);

        /// @brief Used to resize the render targets
        /// @param width The new width
        /// @param height The new height
        void Resize(UINT width, UINT height);

        /// @brief Adds a new render pass to the renderer
        /// @param pass the render pass
        /// @note once added the render pass doesnt need to be managed
        void AddRenderPass(std::unique_ptr<RenderPass> pass) {
            mRenderPasses.push_back(std::move(pass));
        }

        /// @brief Gets the frame data buffer
        /// @return The frame data buffer
        ConstantBuffer<FrameData>* GetFrameDataBuffer() const {
            return mFrameDataBuffer.get();
        }

        /// @brief Gets the point light buffer
        /// @return A raw pointer to the point light buffer
        StructuredBuffer<PointLight, 1024>* GetPointLightBuffer() const {
            return mPointLightBuffer.get();
        }

        /// @brief Gets the current TLAS
        /// @return A raw pointer to the TLAS
        TLAS* GetTLAS() const{
            return mTLASPtr.get();
        }
        
        /// @brief Updates the cameras view matrix
        /// @param matrix The matrix to use
        void SetCameraMatrix(glm::mat4 matrix) {
            mFrameData.ViewMatrix = matrix;
            mFrameData.inverseViewMatrix = glm::inverse(matrix);
        }

        /// @brief Used to update the point lights
        /// @param lights The lights in the scene
        void UpdateLights(std::span<PointLight> lights);

        /// @brief Configures the scenes ambient light
        /// @param strength The strength of the light
        /// @param light The colour of the light
        void SetAmbientLight(const float& strength, const glm::vec3& light) {
            mFrameData.ambientStrength = strength;
            mFrameData.ambientLight = light;
        }

    private:
        GraphicsContext& mContext;
        std::unique_ptr<RenderTargetManager> mRenderTargetsPtr;
        RenderTarget* mColourTarget = nullptr;
        RenderTarget* mNormalTarget = nullptr;
        RenderTarget* mLightingTarget = nullptr;
        DepthTarget* mDepthTarget = nullptr;
    

        std::vector<std::unique_ptr<RenderPass>> mRenderPasses;
        FrameData mFrameData;
        std::unique_ptr<ConstantBuffer<FrameData>> mFrameDataBuffer;
        std::unique_ptr<ImGuiContext> mImGuiContext;
        std::unique_ptr<StructuredBuffer<PointLight, 1024>> mPointLightBuffer;
        std::unique_ptr<TLAS> mTLASPtr;

        bool updateLights = false;
        std::span<PointLight> currentLights;
    };
}
