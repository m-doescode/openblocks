
#pragma once

#include <string>

#include <glad/gl.h>

#include "graphics/gl/rendercontext.h"
#include "util/nocopy.h"

namespace graphics::gl {

class Texture3D : public util::nocopy {
    GLuint textureId;
    
public:
    Texture3D(std::string path, unsigned tileWidth,
              unsigned tileHeight, unsigned tileCount);
    ~Texture3D();

    friend RenderContext;
};

} // namespace graphics::gl