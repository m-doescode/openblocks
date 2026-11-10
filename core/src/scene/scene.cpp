#include <memory>
#include <optional>

#include <glm/glm.hpp>

#include "defaultmesh.h"
#include "graphics/gl/atlastextrenderer.h"
#include "graphics/gl/cubemaptexture.h"
#include "graphics/gl/drawpass.h"
#include "graphics/gl/rendercontext.h"
#include "graphics/gl/renderoptions.h"
#include "graphics/gl/shaderprogram.h"
#include "objects/base/instance.h"
#include "objects/datamodel.h"
#include "objects/service/workspace.h"
#include "scene.h"
#include "scene/g2d.h"
#include "scene/part.h"

// For now
using namespace graphics::gl;

std::optional<RenderContext> scene::internal::renderContext;
static std::shared_ptr<DrawPass> skyboxDrawPass;
static std::shared_ptr<ShaderProgram> skyboxShader;
std::shared_ptr<CubeMapTexture> scene::internal::skyboxTexture;
static std::shared_ptr<Texture> textTexture;
static std::shared_ptr<AtlasTextRenderer> textRenderer;

void scene::setup(int width, int height) {
    internal::renderContext = std::make_optional<RenderContext>();

    internal::setupParts();
    internal::setup2D();

    skyboxShader = std::make_shared<ShaderProgram>("assets/shaders/skybox.vs",
                                                   "assets/shaders/skybox.fs");

    internal::skyboxTexture =
        std::make_shared<CubeMapTexture>(std::array<std::string, 6>{
            "assets/textures/skybox/null_plainsky512_lf.jpg",
            "assets/textures/skybox/null_plainsky512_rt.jpg",
            "assets/textures/skybox/null_plainsky512_up.jpg",
            "assets/textures/skybox/null_plainsky512_dn.jpg",
            "assets/textures/skybox/null_plainsky512_ft.jpg",
            "assets/textures/skybox/null_plainsky512_bk.jpg",
        });

    skyboxDrawPass = std::make_shared<DrawPass>();
    skyboxDrawPass->setMesh(*internal::cubeMesh);

    AtlasTextRenderer::Layout layout = {
        .charWidth = 8,
        .charHeight = 16,
        .atlasRows = 8,
        .atlasColumns = 16,
        .atlasWidth = 8*2*16,
        .atlasHeight = 16*2*8,
    };
    textTexture = std::make_shared<Texture>("assets/textures/debugfnt.bmp");
    textRenderer = std::make_shared<AtlasTextRenderer>(*internal::renderContext,
                                                       *textTexture, layout);
}

void scene::finish() {
    textRenderer = {};
    textTexture = {};

    skyboxDrawPass = {};
    internal::skyboxTexture = {};
    skyboxShader = {};

    internal::finish2D();
    internal::finishParts();

    internal::renderContext = {};
}

static void renderSkybox(const std::shared_ptr<DataModel>& root) {
    auto workspace = root->GetService<Workspace>();
    auto camera = workspace->GetCamera();

    glm::mat4 projection = camera->GetCameraPerspective(
        scene::internal::renderContext->viewport().x,
        scene::internal::renderContext->viewport().y);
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
            scene::internal::skyboxTexture.get(),
        }
    });
    // clang-format on
}

void scene::render(const std::shared_ptr<DataModel>& root) {
    internal::renderContext->clear({ 0.1, 0.1, 0.1, 1 });

    renderSkybox(root);
    internal::renderParts(root);

    textRenderer->drawString("Test!", 0, 0);
}

void scene::setViewport(int width, int height) {
    internal::renderContext->setViewport({ width, height });
}

void scene::setShowDebugStats(bool shown) {}