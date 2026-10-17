#pragma once

#include <glm/fwd.hpp>

namespace graphics::gl {

// Represents the current rendering context
// Provides a few direct functions, such as clearing

class RenderContext {
public:
    void clear(glm::vec4 color);
    void setViewport(glm::vec2 viewport);
};

} // namespace graphics::gl