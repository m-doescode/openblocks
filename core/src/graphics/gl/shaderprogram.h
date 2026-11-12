#pragma once

#include <filesystem>
#include <map>

#include <glad/gl.h>

#include "graphics/gl/uniforms.h"
#include "util/nocopy.h"

namespace graphics::gl {

class DrawPass;
class AtlasTextRenderer;
class FontFace;

class ShaderProgram : public util::nocopy {
    GLuint shaderProgram;

    std::map<std::string, GLint> uniformLocationCache;

    GLuint getLoc(std::string key);
    void setUniform(const std::string& key, const UniformType& value);
    
public:
    ShaderProgram(std::filesystem::path vertexShaderPath,
                  std::filesystem::path fragmentShaderPath);
    ~ShaderProgram();

    // Implementation-specific
    void applyUniforms(const Uniforms& uniforms);

    friend DrawPass;
    friend AtlasTextRenderer;
    friend FontFace;
};

} // namespace graphics::gl