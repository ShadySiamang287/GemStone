#pragma once

#include "Graphics/GPUResource.h"

namespace GEM{
    /// @brief A primitve is a pair of index and vertex buffers
    /// @ingroup Rendering
    struct Primitive {
        std::unique_ptr<VertexBuffer> vertexBuffer;
        std::unique_ptr<IndexBuffer> indexBuffer;
    };
    
    /// @brief A collection of primitives that represent models
    /// @ingroup Rendering
    struct Model{
        std::vector<Primitive> primitives;
    };
}