#pragma once

#include <cstddef>
#include <vector>

namespace graphics::gl {

struct VertexAttribute {
    size_t offset;
    size_t size;
    enum BufferAttributeType {
        FLOAT,
        INT,
        VEC2F,
        VEC3F,
        VEC4F,
        MAT3F,
        MAT4F,
    } type;
};

struct MeshDescription {
    size_t vertexSize;
    std::vector<VertexAttribute> attributes;
};

}