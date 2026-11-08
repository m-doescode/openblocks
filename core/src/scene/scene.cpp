#include <memory>
#include <optional>

#include <glm/glm.hpp>

#include "defaultmesh.h"
#include "graphics/gl/cubemaptexture.h"
#include "graphics/gl/drawpass.h"
#include "graphics/gl/meshdescription.h"
#include "graphics/gl/rendercontext.h"
#include "graphics/gl/renderoptions.h"
#include "graphics/gl/shaderprogram.h"
#include "objects/base/instance.h"
#include "objects/datamodel.h"
#include "objects/service/workspace.h"
#include "scene.h"
#include "scene/part.h"

// For now
using namespace graphics::gl;

static std::optional<RenderContext> renderContext;
static std::shared_ptr<DrawPass> skyboxDrawPass;
static std::shared_ptr<ShaderProgram> skyboxShader;
std::shared_ptr<CubeMapTexture> scene::internal::skyboxTexture;
// Does this actually work?
static auto& skyboxTexture = scene::internal::skyboxTexture;
static std::shared_ptr<ShaderProgram> box2dShader;
static std::shared_ptr<Mesh> box2dMesh;
static std::shared_ptr<DrawPass> box2dPass;
static MeshDescription box2dDescription = {
    sizeof(float) * 3, { { 0, sizeof(float) * 3, VertexAttribute::VEC3F } }
};

void scene::setup(int width, int height) {
    renderContext = std::make_optional<RenderContext>();

    // Setup meshes
    internal::setupParts(*renderContext);

    box2dShader = std::make_shared<ShaderProgram>(
        "assets/shaders/generic2d.vs", "assets/shaders/generic2d.fs");
    skyboxShader = std::make_shared<ShaderProgram>("assets/shaders/skybox.vs",
                                                   "assets/shaders/skybox.fs");

    skyboxTexture = std::make_shared<CubeMapTexture>(std::array<std::string, 6>{
        "assets/textures/skybox/null_plainsky512_lf.jpg",
        "assets/textures/skybox/null_plainsky512_rt.jpg",
        "assets/textures/skybox/null_plainsky512_up.jpg",
        "assets/textures/skybox/null_plainsky512_dn.jpg",
        "assets/textures/skybox/null_plainsky512_ft.jpg",
        "assets/textures/skybox/null_plainsky512_bk.jpg",
    });

    skyboxDrawPass = std::make_shared<DrawPass>();
    skyboxDrawPass->setMesh(*internal::cubeMesh);

    box2dMesh = std::make_shared<Mesh>(*renderContext, box2dDescription, true);
    box2dPass = std::make_shared<DrawPass>();
    box2dPass->setMesh(*box2dMesh);
}

void scene::finish() {
    box2dPass = {};
    skyboxDrawPass = {};
    skyboxTexture = {};
    skyboxShader = {};

    internal::finishParts();

    renderContext = {};
}

static void renderSkybox(const std::shared_ptr<DataModel>& root) {
    auto workspace = root->GetService<Workspace>();
    auto camera = workspace->GetCamera();

    glm::mat4 projection = camera->GetCameraPerspective(
        renderContext->viewport().x, renderContext->viewport().y);
    // Remove translation component of view, making us always at (0, 0, 0)
    glm::mat4 view = glm::mat3(camera->getCameraLookAt());
    auto viewPos = camera->cframe.Position();

    // clang-format off
    skyboxDrawPass->render(*skyboxShader, {
        { "projection", projection },
        { "view", view },
        { "skybox", 1 },
    }, {
        .depthTest = true,
        .depthMask = false,
        .blending = true,
        .cullFace = graphics::gl::RenderOptions::BackFace,
        .multisampling = true,
        .textures = {
            // More efficient to keep skybox texture in same place to avoid unnecessary rebinds
            nullptr,
            skyboxTexture.get(),
        }
    });
    // clang-format on
}

void scene::render(const std::shared_ptr<DataModel>& root) {
    renderContext->clear({ 0.1, 0.1, 0.1, 1 });

    renderSkybox(root);
    internal::renderParts(*renderContext, root);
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

    glm::mat4 proj = glm::ortho(0.f, renderContext->viewport().x,
                                renderContext->viewport().y, 0.f, -1.f, 1.f);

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

void scene::setViewport(int width, int height) {
    renderContext->setViewport({ width, height });
}

void scene::setShowDebugStats(bool shown) {}