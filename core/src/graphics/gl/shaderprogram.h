#pragma once

#include <filesystem>
#include <map>

#include <glad/gl.h>

#include "graphics/gl/uniforms.h"
#include "util/nocopy.h"

namespace graphics::gl {

class DrawPass;

class ShaderProgram : public util::nocopy {
    GLuint shaderProgram;

    std::map<std::string, GLint> uniformLocationCache;

    GLuint getLoc(std::string key);
    
public:
    ShaderProgram(std::filesystem::path vertexShaderPath,
                  std::filesystem::path fragmentShaderPath);
    ~ShaderProgram();

    // Implementation-specific
    void applyUniforms(const Uniforms& uniforms);

    friend DrawPass;
};

} // namespace graphics::gl