#pragma once

#include <glm/glm.hpp>

namespace GEM{
    /// @brief The vertex definition uses
    /// @ingroup Graphics
    struct Vertex{
        glm::vec3 position;
        glm::vec3 normal;
    };

    /// @brief The frame data used by the engine
    /// @ingroup Graphics
    struct FrameData {
        glm::mat4 ViewMatrix;
        glm::mat4 ProjectionMatrix;
        glm::mat4 inverseViewMatrix;
        glm::mat4 inverseProjMat;
        glm::vec3 ambientLight;
        float ambientStrength;
        int lightCount;
        glm::vec3 padding;
    };

    /// @brief The point light data passed to the gpu
    /// @ingroup Graphics
    struct PointLight {
        glm::vec4 positionRange = {0.f, 0.f, 0.f, 10.f};
        glm::vec4 colourIntensity = {1.f, 1.f, 1.f, 1.f};
    };
}
