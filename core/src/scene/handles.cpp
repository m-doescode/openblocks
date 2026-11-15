#include <memory>

#include "common.h"
#include "defaultmesh.h"
#include "graphics/gl/drawpass.h"
#include "graphics/gl/shaderprogram.h"
#include "handles.h"
#include "internal.h"
#include "objects/service/selection.h"
#include "partselection.h"
#include "scene.h"

using namespace graphics::gl;

static std::shared_ptr<ShaderProgram> handlesShader;
static std::shared_ptr<DrawPass> moveHandlesPass, sizeHandlesPass;

static CFrame XYZToZXY(glm::vec3(0, 0, 0), -glm::vec3(1, 0, 0),
                       glm::vec3(0, 0, 1));

void scene::internal::setUpHandles() {
    handlesShader = std::make_shared<ShaderProgram>("assets/shaders/handle.vs",
                                                    "assets/shaders/handle.fs");
    moveHandlesPass = std::make_shared<DrawPass>();
    moveHandlesPass->setMesh(*internal::arrowMesh);
    sizeHandlesPass = std::make_shared<DrawPass>();
    sizeHandlesPass->setMesh(*internal::sphereMesh);
}

void scene::internal::finishHandles() { handlesShader = {}; }

void scene::internal::renderHandles(const std::shared_ptr<DataModel>& root) {
    if (!editorToolHandles.active) return;

    auto workspace = root->GetService<Workspace>();
    auto camera = workspace->GetCamera();
    auto assembly =
        PartSelection::FromSelection(gDataModel->GetService<Selection>());
    if (assembly.size() == Vector3::ZERO) return;

    auto viewportWidth = renderContext->viewport().x,
         viewportHeight = renderContext->viewport().y;

    // view/projection transformations
    glm::mat4 projection =
        camera->GetCameraPerspective(viewportWidth, viewportHeight);
    glm::mat4 view = camera->getCameraLookAt();
    auto viewPos = camera->cframe.Position();

    auto sunLight = graphics::DirLight{
        .direction = glm::vec3(-0.2f, -1.0f, -0.3f),
        .ambient = glm::vec3(0.2f, 0.2f, 0.2f),
        .diffuse = glm::vec3(0.5f, 0.5f, 0.5f),
        .specular = glm::vec3(1.0f, 1.0f, 1.0f),
    };

    for (auto face : HandleFace::Faces) {
        glm::mat4 model = getHandleCFrame(face);
        model = glm::scale(model, (glm::vec3)handleSize(face));
        glm::mat3 normalMatrix = glm::mat3(glm::transpose(glm::inverse(model)));

        DrawPass* drawPass;
        if (editorToolHandles.handlesType == HandlesType::MoveHandles) {
            drawPass = moveHandlesPass.get();
        } else {
            drawPass = sizeHandlesPass.get();
        }

        // clang-format off
        drawPass->render(*handlesShader, {
            { "projection", projection },
            { "view", view },
            { "sunLight", graphics::DirLight{
                        .direction = glm::vec3(-0.2f, -1.0f, -0.3f),
                        .ambient = glm::vec3(0.2f, 0.2f, 0.2f),
                        .diffuse = glm::vec3(0.5f, 0.5f, 0.5f),
                        .specular = glm::vec3(1.0f, 1.0f, 1.0f),
            } },
            { "numPointLights", 0 },
            { "studs", 0 },
            { "skybox", 1 },
            { "viewPos", viewPos },

            { "model", model },
            { "material", graphics::Material{
                    .diffuse =
                        editorToolHandles.handlesType == HandlesType::RotateHandles
                        ? (glm::vec3)(XYZToZXY * glm::abs(face.normal))
                        : glm::abs(face.normal),
                    .specular = glm::vec3(0.5f, 0.5f, 0.5f),
                    .shininess = 16.0f,
                }},
            { "normalMatrix", normalMatrix },
        }, {
            .depthTest = true,
            .blending = true,
            .cullFace = graphics::gl::RenderOptions::FrontFace,
            .multisampling = true,
            .textures = {}
        });
        // clang-format on
    }

    // 2d square overlay
    for (auto face : HandleFace::Faces) {
        CFrame cframe = getHandleCFrame(face);

        glm::vec4 screenPos =
            projection * view * glm::vec4((glm::vec3)cframe.Position(), 1.0f);
        screenPos /= screenPos.w;
        screenPos += 1;
        screenPos /= 2;
        screenPos.y = 1 - screenPos.y;
        screenPos *= glm::vec4(glm::vec2(viewportWidth, viewportHeight), 1, 1);

        scene::drawRect({ screenPos.x - 3, screenPos.y - 3 }, { 6, 6 },
                        { 0, 1, 1, 1 });
    }
}