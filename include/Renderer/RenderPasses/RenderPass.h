#pragma once

#include "Graphics/Model.h"
#include "Renderer/RenderTargetManager.h"

namespace GEM{
    /// @brief An abstract class used to encapsulate a render pass
    /// @ingroup Rendering
    class GEM_API RenderPass{
    public:
        /// @brief A virtual deconstructor for the render passes
        virtual ~RenderPass() = default;

        /// @brief The abstract function used define the behaviour of each render pass
        /// @param manager The render target manager
        /// @param models The models to render
        virtual void Render(RenderTargetManager& manager, std::span<Model> models) = 0;
    
        /// @brief The function used to give each render pass an imgui window
        virtual void OnImGuiRender() {}
    };
}