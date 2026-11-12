#include <memory>
#include <optional>

#include <glm/glm.hpp>

#include "defaultmesh.h"
#include "graphics/gl/cubemaptexture.h"
#include "graphics/gl/drawpass.h"
#include "graphics/gl/fontrenderer.h"
#include "graphics/gl/rendercontext.h"
#include "graphics/gl/renderoptions.h"
#include "graphics/gl/shaderprogram.h"
#include "objects/base/instance.h"
#include "objects/datamodel.h"
#include "objects/hint.h"
#include "objects/message.h"
#include "objects/service/workspace.h"
#include "scene.h"
#include "scene/g2d.h"
#include "scene/part.h"

// For now
using namespace graphics::gl;

// TODO: Should these really be shared_ptrs, considering we
// deallocate them manually?
std::optional<RenderContext> scene::internal::renderContext;
static std::shared_ptr<DrawPass> skyboxDrawPass;
static std::shared_ptr<ShaderProgram> skyboxShader;
std::shared_ptr<CubeMapTexture> scene::internal::skyboxTexture;
static std::shared_ptr<FontRenderer> fontRenderer;
static std::shared_ptr<Font> sansSerif;

void scene::setup(int width, int height) {
    internal::renderContext = std::make_optional<RenderContext>();
    internal::renderContext->setViewport({ width, height });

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

    fontRenderer = std::make_shared<FontRenderer>(*internal::renderContext);
    sansSerif = std::make_shared<Font>(
        *fontRenderer, "assets/font/LiberationSans-Regular.ttf");
}

void scene::finish() {
    sansSerif = {};
    fontRenderer = {};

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

static void renderMessages(const std::shared_ptr<DataModel>& root) {
    auto workspace = root->GetService<Workspace>();

    auto viewportWidth = scene::internal::renderContext->viewport().x,
         viewportHeight = scene::internal::renderContext->viewport().y;

    float textSize = 16.f;

    for (auto& inst : workspace->GetDescendants()) {
        auto message = std::dynamic_pointer_cast<Message>(inst);
        if (!message) continue;

        float textWidth = sansSerif->calcTextWidth(message->text, textSize);

        // Render hint
        if (message->GetType() == Hint::Type()) {
            scene::drawRect({ 0, 0 }, { viewportWidth, 20 },
                            glm::vec4(0, 0, 0, 1));
            sansSerif->drawText(message->text, (viewportWidth - textWidth) / 2,
                                0, textSize);
        } else {
            // Don't draw if text is empty
            if (message->text == "") continue;

            float strokedTextWidth =
                sansSerif->calcTextWidth(message->text, textSize, true);
            scene::drawRect({ 0, 0 }, { viewportWidth, viewportHeight },
                            glm::vec4(0.5, 0.5, 0.5, 0.5));
            sansSerif->drawText(message->text,
                                ((float)viewportWidth - textWidth) / 2,
                                ((float)viewportHeight - textSize) / 2,
                                textSize, glm::vec3(0), true);
            sansSerif->drawText(message->text,
                                ((float)viewportWidth - strokedTextWidth) / 2,
                                ((float)viewportHeight - textSize) / 2,
                                textSize, glm::vec3(1), false);
        }
    }
}

float i = 16;
void scene::render(const std::shared_ptr<DataModel>& root) {
    internal::renderContext->clear({ 0.1, 0.1, 0.1, 1 });

    renderSkybox(root);
    internal::renderParts(root);
    renderMessages(root);

    if (i < 200.f) {
        i += 0.1;
    }

    // if (i > 0) {
    // i -= 0.1;
    // }

    sansSerif->drawText("Hi!", 0, 0, i, { 0, 0, 0 }, true);
    sansSerif->drawText("Hi!", 0, 0, i);

    // sansSerif->drawText(std::format("Size: {}", i), 0,
    //                     internal::renderContext->viewport().y - 16, 16);
}

void scene::setViewport(int width, int height) {
    internal::renderContext->setViewport({ width, height });
}

void scene::setShowDebugStats(bool shown) {}