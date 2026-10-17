#pragma once

#include <glad/gl.h>

#include "graphics/gl/mesh.h"
#include "graphics/gl/renderoptions.h"
#include "graphics/gl/shaderprogram.h"
#include "graphics/gl/uniforms.h"
#include "util/nocopy.h"

namespace graphics::gl {

class DrawPass : public util::nocopy {
    GLuint vertexArray;
    const Mesh* mesh = nullptr;

public:
    DrawPass();
    ~DrawPass();

    void setMesh(const Mesh& mesh);

    void render(ShaderProgram& shader, const Uniforms& uniforms, const RenderOptions& options);
};

} // namespace graphics::gl