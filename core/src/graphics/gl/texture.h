#pragma once

#include <string>

#include <glad/gl.h>

#include "graphics/gl/rendercontext.h"
#include "util/nocopy.h"

namespace graphics::gl {

class Texture : public util::nocopy {
    GLuint textureId;

public:
    Texture(std::string path, bool mipMaps = true);
    ~Texture();

    friend RenderContext;
};

} // namespace graphics::gl