#pragma once

#include <glm/fwd.hpp>

#include "renderoptions.h"

namespace graphics::gl {

// Represents the current rendering context
// Provides a few direct functions, such as clearing

class RenderContext {
    float viewportWidth, viewportHeight;

public:
    void clear(glm::vec4 color);
    void setViewport(glm::vec2 viewport);
    glm::vec2 viewport();

    // Implementation-specific
    static void applyRenderOptions(const RenderOptions& renderOptions);
};

} // namespace graphics::gl