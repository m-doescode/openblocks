#pragma once

#include <map>
#include <string>
#include <variant>

#include <glm/glm.hpp>
#include "graphics/types/light.h"
#include "graphics/types/material.h"

namespace graphics::gl {

struct UniformType : public std::variant<
    int,
    float,
    glm::vec2,
    glm::vec3,
    glm::vec4,
    glm::mat3,
    glm::mat4,
    DirLight,
    PointLight,
    Material,
    std::vector<UniformType>
    > {

    using variant::variant;
};

using Uniforms = std::map<std::string, UniformType>;
}