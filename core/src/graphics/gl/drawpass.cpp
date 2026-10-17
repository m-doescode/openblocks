#include <map>

#include "drawpass.h"
#include "rendercontext.h"
#include "meshdescription.h"

using namespace graphics::gl;

DrawPass::DrawPass() { glGenVertexArrays(1, &vertexArray); }

DrawPass::~DrawPass() { glGenVertexArrays(1, &vertexArray); }

static const std::map<VertexAttribute::BufferAttributeType, int> attributeTypeColumns = {
    { VertexAttribute::MAT3F, 3 },
    { VertexAttribute::MAT4F, 4 },
};

static const std::map<VertexAttribute::BufferAttributeType, int> attributeTypeRows = {
    { VertexAttribute::VEC2F, 2 },
    { VertexAttribute::VEC3F, 3 },
    { VertexAttribute::MAT3F, 3 },
    { VertexAttribute::MAT4F, 4 },
};

static const std::map<VertexAttribute::BufferAttributeType, GLuint> attributeUnitType = {
    { VertexAttribute::FLOAT, GL_FLOAT },
    { VertexAttribute::INT, GL_INT },
    { VertexAttribute::VEC2F, GL_FLOAT },
    { VertexAttribute::VEC3F, GL_FLOAT },
    { VertexAttribute::VEC4F, GL_FLOAT },
    { VertexAttribute::MAT3F, GL_FLOAT },
    { VertexAttribute::MAT4F, GL_FLOAT },
};

void DrawPass::setMesh(const Mesh& mesh) {
    glBindVertexArray(vertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vertexBuffer);

    // Add description onto vertex arrays
    int i = 0;
    for (auto& attrib : mesh.description->attributes) {
        int rows = attributeTypeRows.count(attrib.type) > 0 ? attributeTypeRows.at(attrib.type) : 1;
        int cols = attributeTypeColumns.count(attrib.type) > 0 ? attributeTypeColumns.at(attrib.type) : 1;
        GLuint type = attributeUnitType.at(attrib.type);

        for (int col = 0; col < cols; col++) {
            glVertexAttribPointer(
                i, rows,
                type, GL_FALSE, mesh.description->vertexSize,
                reinterpret_cast<void*>(attrib.offset + col * rows * sizeof(float)));
            glEnableVertexAttribArray(i++);
        }
    }

    this->mesh = &mesh;
}

void DrawPass::render(ShaderProgram &shader, const Uniforms &uniforms, const RenderOptions &options) {
    glUseProgram(shader.shaderProgram);
    shader.applyUniforms(uniforms);
    RenderContext::applyRenderOptions(options);

    glBindVertexArray(vertexArray);
    glDrawArrays(GL_TRIANGLES, 0, mesh->vertexCount);
}