#pragma once

#include <glad/gl.h>

#include "graphics/gl/uniforms.h"
#include "util/nocopy.h"

namespace graphics::gl {

class DrawPass;

class ShaderProgram : public util::nocopy {
    GLuint shaderProgram;

public:
    ShaderProgram();
    ~ShaderProgram();

    // Implementation-specific
    void applyUniforms(const Uniforms& uniforms);

    friend DrawPass;
};

} // namespace graphics::gl