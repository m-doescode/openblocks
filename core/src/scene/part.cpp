#include "enum/surface.h"
#include "graphics/gl/drawpass.h"
#include "graphics/gl/mesh.h"
#include "graphics/gl/shaderprogram.h"
#include "graphics/gl/texture3d.h"
#include "graphics/gl/uniforms.h"
#include "graphics/types/light.h"
#include "objects/datamodel.h"
#include "objects/part/basepart.h"
#include "objects/part/part.h"
#include "objects/part/wedgepart.h"
#include "objects/service/workspace.h"
#include "part.h"
#include "scene/defaultmesh.h"
#include "scene/scene.h"

using namespace graphics::gl;

static std::map<Mesh*, std::shared_ptr<DrawPass>> drawPasses;
static std::shared_ptr<ShaderProgram> partMaterialShader;
static std::shared_ptr<ShaderProgram> surfaceOrnamentShader;
static std::shared_ptr<Texture3D> studsTexture;

void scene::internal::setupParts(RenderContext& renderContext) {
    internal::setupMeshes(renderContext);

    partMaterialShader = std::make_shared<ShaderProgram>(
        "assets/shaders/phong.vs", "assets/shaders/phong.fs");
    surfaceOrnamentShader = std::make_shared<ShaderProgram>(
        "assets/shaders/ghost.vs", "assets/shaders/ghost.fs");
    studsTexture =
        std::make_shared<Texture3D>("assets/textures/studs.png", 128, 128, 6);
    for (auto mesh : {
             internal::cubeMesh,
             internal::wedgeMesh,
             internal::sphereMesh,
             internal::arrowMesh,
             internal::outlineMesh,
             internal::cylinderMesh,
             internal::cylinderCheapMesh,
         }) {
        drawPasses.emplace(mesh, std::make_shared<DrawPass>());
        drawPasses[mesh]->setMesh(*mesh);
    }
}

void scene::internal::finishParts() {
    drawPasses.clear();
    studsTexture = {};
    partMaterialShader = {};
    surfaceOrnamentShader = {};
    internal::cleanupMeshes();
}

// TODO: Maybe move this logic into BasePart itself?
static Mesh* meshOfPart(std::shared_ptr<BasePart>& basePart) {
    if (auto part = std::dynamic_pointer_cast<Part>(basePart)) {
        switch (part->shape) {
        case PartType::Ball:
            return scene::internal::sphereMesh;
        case PartType::Block:
            return scene::internal::cubeMesh;
        case PartType::Cylinder:
            return scene::internal::cylinderMesh;
        default:
            panic();
        }
    } else if (auto part = std::dynamic_pointer_cast<WedgePart>(basePart)) {
        return scene::internal::wedgeMesh;
    }

    panic();
}

// Motor/Hinge ornament
static void renderSurfaceOrnaments(std::shared_ptr<BasePart>& part,
                                   const glm::mat4& projection,
                                   const glm::mat4& view) {
    auto drawPass = drawPasses[scene::internal::cylinderCheapMesh];

    for (int i = 0; i < 6; i++) {
        NormalId face = (NormalId)i;
        SurfaceType type = part->GetSurfaceFromFace(face);
        if (type <= SurfaceType::Universal) continue;

        Vector3 surfaceCenter =
            part->cframe * (normalFromFace(face) * part->size / 2.f);

        glm::mat4 model = CFrame::pointToward(
            surfaceCenter, part->cframe.Rotation() * normalFromFace(face));

        if (type == SurfaceType::Motor) {
            glm::mat4 model2 = glm::scale(model, glm::vec3(0.6, 0.6, 0.2));
            // clang-format off
            drawPass->render(*surfaceOrnamentShader, {
                { "projection", projection },
                { "view", view },
                { "color", glm::vec3(0.12f, 0.12f, 0.12f) },

                { "model", model2 },
                { "transparency", part->transparency },
            }, {
                .depthTest = true,
                .depthMask = true,
                .blending = true,
                .cullFace = graphics::gl::RenderOptions::FrontFace,
                .multisampling = true,
                .textures = {
                }
            });
            // clang-format on
        }

        model = glm::scale(model, glm::vec3(0.4, 0.4, 0.4));
        // clang-format off
        drawPass->render(*surfaceOrnamentShader, {
            { "projection", projection },
            { "view", view },
            { "color", glm::vec3(0.87f, 0.87f, 0.0f) },

            { "model", model },
            { "transparency", part->transparency },
        }, {
            .depthTest = true,
            .depthMask = true,
            .blending = true,
            .cullFace = graphics::gl::RenderOptions::FrontFace,
            .multisampling = true,
            .textures = {
            }
        });
        // clang-format on
    }
}

static void renderPart(std::shared_ptr<BasePart>& part,
                       const glm::mat4& projection, const glm::mat4& view,
                       const graphics::DirLight& sunLight,
                       const glm::vec3& viewPos) {
    auto drawPass = drawPasses[meshOfPart(part)];

    glm::mat4 model = part->cframe;
    auto size = part->GetEffectiveSize();
    model = glm::scale(model, (glm::vec3)size);
    glm::mat3 normalMatrix = glm::mat3(glm::transpose(glm::inverse(model)));

    // clang-format off
    drawPass->render(*partMaterialShader, {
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
                .diffuse = part->color,
                .specular = glm::vec3(0.5f, 0.5f, 0.5f),
                .shininess = 16.0f,
            } },
        { "normalMatrix", normalMatrix },
        { "texScale", size },
        { "transparency", part->transparency },
        { "reflectance", part->reflectance },
        { "surfaces", std::vector<UniformType> {
                static_cast<int>(part->rightSurface),
                static_cast<int>(part->topSurface),
                static_cast<int>(part->backSurface),
                static_cast<int>(part->leftSurface),
                static_cast<int>(part->bottomSurface),
                static_cast<int>(part->frontSurface),
            } },
    }, {
        .depthTest = true,
        .depthMask = true,
        .blending = true,
        .cullFace = graphics::gl::RenderOptions::FrontFace,
        .multisampling = true,
        .textures = {
            studsTexture.get(),
            scene::internal::skyboxTexture.get(),
        }
    });
    // clang-format on

    renderSurfaceOrnaments(part, projection, view);
}

void scene::internal::renderParts(RenderContext& renderContext,
                                  const std::shared_ptr<DataModel>& root) {
    auto workspace = root->GetService<Workspace>();
    auto camera = workspace->GetCamera();
    std::multimap<float, std::shared_ptr<BasePart>> transparentPartsByDistance;

    auto sunLight = graphics::DirLight{
        .direction = glm::vec3(-0.2f, -1.0f, -0.3f),
        .ambient = glm::vec3(0.2f, 0.2f, 0.2f),
        .diffuse = glm::vec3(0.5f, 0.5f, 0.5f),
        .specular = glm::vec3(1.0f, 1.0f, 1.0f),
    };

    glm::mat4 projection = camera->GetCameraPerspective(
        renderContext.viewport().x, renderContext.viewport().y);
    glm::mat4 view = camera->getCameraLookAt();
    auto viewPos = camera->cframe.Position();

    for (auto& inst : workspace->GetDescendants()) {
        auto part = std::dynamic_pointer_cast<BasePart>(inst);
        if (!part) continue;

        if (part->transparency == 1.0f) {
            continue;
        } else if (part->transparency == 0.0f) {
            renderPart(part, projection, view, sunLight, viewPos);
        } else {
            auto distance =
                (camera->cframe.Position() - part->position()).Magnitude();
            transparentPartsByDistance.emplace(distance, part);
        }
    }

    // Use sorting for now for transparent parts
    // lowkey icba to write an OIT thingy right now
    for (auto& [_, part] : transparentPartsByDistance) {
        renderPart(part, projection, view, sunLight, viewPos);
    }
}