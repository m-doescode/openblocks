#include <limits>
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
#include "torus.h"

using namespace graphics::gl;
using scene::internal::renderContext;

static std::shared_ptr<ShaderProgram> handlesShader;
static std::shared_ptr<Mesh> arcMesh;
static std::shared_ptr<DrawPass> moveHandlesPass, sizeHandlesPass, arcPass;

static CFrame XYZToZXY(glm::vec3(0, 0, 0), -glm::vec3(1, 0, 0),
                       glm::vec3(0, 0, 1));

void scene::internal::setUpHandles() {
    handlesShader = std::make_shared<ShaderProgram>("assets/shaders/handle.vs",
                                                    "assets/shaders/handle.fs");
    moveHandlesPass = std::make_shared<DrawPass>();
    moveHandlesPass->setMesh(*internal::arrowMesh);
    sizeHandlesPass = std::make_shared<DrawPass>();
    sizeHandlesPass->setMesh(*internal::sphereMesh);
    arcMesh = std::make_shared<Mesh>(*renderContext, partMeshDescription, true);
    arcPass = std::make_shared<DrawPass>();
    arcPass->setMesh(*arcMesh);
}

void scene::internal::finishHandles() { handlesShader = {}; }

static void renderNormalHandles(const std::shared_ptr<DataModel>& root) {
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

        auto material = graphics::Material{
            .diffuse =
                editorToolHandles.handlesType == HandlesType::RotateHandles
                    ? (glm::vec3)(XYZToZXY * glm::abs(face.normal))
                    : glm::abs(face.normal),
            .specular = glm::vec3(0.5f, 0.5f, 0.5f),
            .shininess = 16.0f,
        };

        // clang-format off
        drawPass->render(*handlesShader, {
            { "projection", projection },
            { "view", view },
            { "sunLight", sunLight },
            { "numPointLights", 0 },
            { "studs", 0 },
            { "skybox", 1 },
            { "viewPos", viewPos },

            { "model", model },
            { "material", material},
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

static float lastArcRadius = std::numeric_limits<float>::quiet_NaN();

static void renderRotationArcs(const std::shared_ptr<DataModel>& root) {
    if (!editorToolHandles.active ||
        editorToolHandles.handlesType != HandlesType::RotateHandles)
        return;

    auto workspace = root->GetService<Workspace>();
    auto camera = workspace->GetCamera();
    auto assembly =
        PartSelection::FromSelection(gDataModel->GetService<Selection>());
    if (assembly.size() == Vector3::ZERO) return; // No parts are selected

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

    // clang-format off
    float radius = glm::max(assembly.size().X(),
        assembly.size().Y(), assembly.size().Z()) / 2.f + 2.f;
    // clang-format on

    if (radius != lastArcRadius) {
        lastArcRadius = radius;

        float* vertices;
        size_t numVertices;
        genTorus(radius, 0.05f, 20, 20, vertices, numVertices);
        arcMesh->uploadMeshData(vertices, numVertices * sizeof(float) * 8);

        delete[] vertices;
    }

    for (HandleFace face : HandleFace::Faces) {
        if (glm::any(glm::lessThan(face.normal, glm::vec3(0)))) continue;
        glm::mat4 model =
            assembly.assemblyOrigin() *
            CFrame(glm::vec3(0), face.normal, glm::vec3(0, 1.01, 0.1));

        auto material = graphics::Material{
            .diffuse = glm::abs(face.normal),
            .specular = glm::vec3(0.5f, 0.5f, 0.5f),
            .shininess = 16.0f,
        };

        glm::mat3 normalMatrix = glm::mat3(glm::transpose(glm::inverse(model)));

        // clang-format off
        arcPass->render(*handlesShader, {
            { "projection", projection },
            { "view", view },
            { "sunLight", sunLight, },
            { "numPointLights", 0 },
            { "studs", 0 },
            { "skybox", 1 },
            { "viewPos", viewPos },

            { "model", model },
            { "material", material},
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
}

void scene::internal::renderHandles(const std::shared_ptr<DataModel>& root) {
    // Normal handles above rotation arcs
    renderRotationArcs(root);
    renderNormalHandles(root);
}