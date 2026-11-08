#include <glm/ext/matrix_clip_space.hpp>

#include "g2d.h"
#include "graphics/gl/drawpass.h"
#include "graphics/gl/mesh.h"
#include "graphics/gl/shaderprogram.h"
#include "scene.h"

using namespace graphics::gl;

static std::shared_ptr<ShaderProgram> box2dShader;
static std::shared_ptr<Mesh> box2dMesh;
static std::shared_ptr<DrawPass> box2dPass;
static MeshDescription box2dDescription = {
    sizeof(float) * 3, { { 0, sizeof(float) * 3, VertexAttribute::VEC3F } }
};

void scene::internal::setup2D() {
    box2dShader = std::make_shared<ShaderProgram>(
        "assets/shaders/generic2d.vs", "assets/shaders/generic2d.fs");
    box2dMesh = std::make_shared<Mesh>(*internal::renderContext,
                                       box2dDescription, true);
    box2dPass = std::make_shared<DrawPass>();
    box2dPass->setMesh(*box2dMesh);
}

void scene::internal::finish2D() {
    box2dPass = {};
    box2dMesh = {};
    box2dShader = {};
}

// clang-format off
#define VERTS_OF_RECT(_X0, _Y0, _X1, _Y1, _Z) \
        _X0, _Y0, _Z, \
        _X1, _Y0, _Z, \
        _X1, _Y1, _Z, \
                      \
        _X0, _Y0, _Z, \
        _X0, _Y1, _Z, \
        _X1, _Y1, _Z,
// clang-format on

void scene::drawRect(util::vec2i pos, util::vec2i size, glm::vec4 fill,
                     glm::vec4 outline, int outlineThickness) {
    // Multiply color
    outline = { glm::vec3(outline) * outline.a, outline.a };
    fill = { glm::vec3(fill) * fill.a, fill.a };

    glm::mat4 proj =
        glm::ortho(0.f, internal::renderContext->viewport().x,
                   internal::renderContext->viewport().y, 0.f, -1.f, 1.f);

    float x0 = static_cast<float>(pos.x);
    float y0 = static_cast<float>(pos.y);
    float x1 = x0 + static_cast<float>(size.x);
    float y1 = y0 + static_cast<float>(size.y);

    // Draw the fill
    if (fill.w > 0) {
        // clang-format off
        float verts[] = {
            VERTS_OF_RECT(x0, y0, x1, y1, 0)
        };
        // clang-format on

        // clang-format off
        box2dMesh->uploadMeshData(verts, sizeof(verts));
        box2dPass->render(*box2dShader, {
            { "aColor", fill },
            { "projection", proj },
        }, {
            .depthTest = false,
            // Disabling this for some reason causes artifacts, so we
            // definitely don't want to turn it off
            // TODO: Find out why
            .depthMask = true,
            .blending = true,
            .cullFace = graphics::gl::RenderOptions::NeitherFace,
            .multisampling = true,
        });
    }
    
    // Draw the outline
    if (outline.w > 0) {
        // Note: According to online resources, glLineWidth does not work reliably
        // between all platforms. So instead I construct the sides out of tris
        // clang-format off
        float verts[] = {
            // Left top right bottom
            VERTS_OF_RECT(x0, y0, x0 + outlineThickness, y1, 0)
            VERTS_OF_RECT(x0, y0, x1, y0 + outlineThickness, 0)
            VERTS_OF_RECT(x1 - outlineThickness, y0, x1, y1, 0)
            VERTS_OF_RECT(x0, y1 - outlineThickness, x1, y1, 0)
        };
        // clang-format on

        // clang-format off
        box2dMesh->uploadMeshData(verts, sizeof(verts));
        box2dPass->render(*box2dShader, {
            { "aColor", outline },
            { "projection", proj },
        }, {
            .depthTest = false,
            // Disabling this for some reason causes artifacts, so we
            // definitely don't want to turn it off
            // TODO: Find out why
            .depthMask = true,
            .blending = true,
            .cullFace = graphics::gl::RenderOptions::NeitherFace,
            .multisampling = true,
        });
    }
}