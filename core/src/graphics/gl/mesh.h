#pragma once

#include <glad/gl.h>

#include "graphics/gl/meshdescription.h"
#include "graphics/gl/rendercontext.h"
#include "util/nocopy.h"

namespace graphics::gl {

class Mesh : util::nocopy {
    const MeshDescription* description;

    GLuint vertexBuffer;
public:
    Mesh(RenderContext& context, const MeshDescription& description);
    ~Mesh();

    void uploadMeshData(void* data, size_t size);
};

} // namespace graphics::gl