#pragma once

#include <array>
#include <string>

#include <glad/gl.h>

#include "graphics/gl/rendercontext.h"
#include "util/nocopy.h"

namespace graphics::gl {

class CubeMapTexture : public util::nocopy {
    GLuint textureId;

public:
    CubeMapTexture(std::array<std::string, 6> faces);
    ~CubeMapTexture();

    friend RenderContext;
};

} // namespace graphics::gl