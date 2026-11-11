#include <fstream>
#include <variant>
#include <glm/gtc/type_ptr.hpp>
#include "graphics/gl/uniforms.h"
#include "logger.h"
#include "shaderprogram.h"
#include "util/utils.h"
#include "util/views.h"

using namespace graphics::gl;

static void checkShaderStatus(std::string path, GLuint shader) {
    int success;
    char infoLog[512];

    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success) return;

    glGetShaderInfoLog(shader, 512, NULL, infoLog);
    Logger::error("{}: Shader compile error: {}", path, infoLog);
}

static void checkShaderProgramStatus(std::string path, GLuint program) {
    int success;
    char infoLog[512];

    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (success) return;

    glGetProgramInfoLog(program, 512, NULL, infoLog);
    Logger::error("{}: Shader link error: {}", path, infoLog);
}

static GLuint compileShader(GLenum type, const std::string& source, const std::string& dbgPath) {
    GLuint shader = glCreateShader(type);

    const char* shaderSources[] = { source.c_str() };
    GLint shaderSourceSizes[] = { (GLint) source.size() };
    glShaderSource(shader, 1, shaderSources, shaderSourceSizes);
    glCompileShader(shader);
    checkShaderStatus(dbgPath, shader);
    return shader;
}

ShaderProgram::ShaderProgram(std::filesystem::path vertexShaderPath, std::filesystem::path fragmentShaderPath) {
    std::stringstream vertexShaderStream, fragmentShaderStream;
    vertexShaderStream << std::ifstream(vertexShaderPath).rdbuf();
    fragmentShaderStream << std::ifstream(fragmentShaderPath).rdbuf();
    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexShaderStream.str(), vertexShaderPath.string());
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentShaderStream.str(), fragmentShaderPath.string());

    auto dbgPath = std::format("{}+{}", vertexShaderPath.string(), fragmentShaderPath.string());
    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    checkShaderProgramStatus(dbgPath, shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
}

ShaderProgram::~ShaderProgram() {
    glDeleteProgram(shaderProgram);
}

GLuint ShaderProgram::getLoc(std::string key) {
    if (uniformLocationCache.count(key)) {
            return uniformLocationCache[key];
        } else {
            return uniformLocationCache[key] = glGetUniformLocation(shaderProgram, key.c_str());
        }
}

void ShaderProgram::setUniform(const std::string& key, const UniformType& value) {
    std::visit(util::match {
        [&](const int& i) {
            glUniform1i(getLoc(key), i);
        },
        [&](const float& f) {
            glUniform1f(getLoc(key), f);
        },
        [&](const glm::vec2& vec) {
            glUniform2f(getLoc(key), vec.x, vec.y);
        },
        [&](const glm::vec3& vec) {
            glUniform3f(getLoc(key), vec.x, vec.y, vec.z);
        },
        [&](const glm::vec4& vec) {
            glUniform4f(getLoc(key), vec.x, vec.y, vec.z, vec.w);
        },
        [&](const glm::mat3& mat) {
            glUniformMatrix3fv(getLoc(key), 1, GL_FALSE, glm::value_ptr(mat));
        },
        [&](const glm::mat4& mat) {
            glUniformMatrix4fv(getLoc(key), 1, GL_FALSE, glm::value_ptr(mat));
        },
        [&](const DirLight& light) {
            glUniform3f(getLoc(key + ".direction"), light.direction.x, light.direction.y, light.direction.z);
            glUniform3f(getLoc(key + ".ambient"), light.ambient.x, light.ambient.y, light.ambient.z);
            glUniform3f(getLoc(key + ".diffuse"), light.diffuse.x, light.diffuse.y, light.diffuse.z);
            glUniform3f(getLoc(key + ".specular"), light.specular.x, light.specular.y, light.specular.z);
        },
        [&](const PointLight& light) {
            glUniform3f(getLoc(key + ".position"), light.position.x, light.position.y, light.position.z);
            glUniform3f(getLoc(key + ".ambient"), light.ambient.x, light.ambient.y, light.ambient.z);
            glUniform3f(getLoc(key + ".diffuse"), light.diffuse.x, light.diffuse.y, light.diffuse.z);
            glUniform3f(getLoc(key + ".specular"), light.specular.x, light.specular.y, light.specular.z);

            glUniform1f(getLoc(key + ".constant"), light.constant);
            glUniform1f(getLoc(key + ".linear"), light.linear);
            glUniform1f(getLoc(key + ".quadratic"), light.quadratic);
        },
        [&](const Material& material) {
            glUniform3f(getLoc(key + ".diffuse"), material.diffuse.x, material.diffuse.y, material.diffuse.z);
            glUniform3f(getLoc(key + ".specular"), material.specular.x, material.specular.y, material.specular.z);
            glUniform1f(getLoc(key + ".shininess"), material.shininess);
        },
        [&](const std::vector<UniformType>& vector) {
            for (auto [i, value] : util::enumerated(vector)) {
                setUniform(key + "[" + std::to_string(i) + "]", value);
            }
        },
    }, value);
}

void ShaderProgram::applyUniforms(const Uniforms& uniforms) {
    for (auto& [key, value] : uniforms) {
        setUniform(key, value);
    }
}