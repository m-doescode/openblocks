#pragma once

#include <string>

#include <glad/gl.h>

#include "graphics/gl/rendercontext.h"
#include "util/nocopy.h"

namespace graphics::gl {

enum class FilteringMode { NearestNeighbor, Linear };

class Texture : public util::nocopy {
    GLuint textureId;

public:
    Texture(std::string path, bool mipMaps = true,
            FilteringMode filtering = FilteringMode::NearestNeighbor);
    ~Texture();

    friend RenderContext;
};

} // namespace graphics::gl