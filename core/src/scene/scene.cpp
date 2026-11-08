#include <map>
#include <memory>
#include <optional>

#include <glm/glm.hpp>

#include "defaultmesh.h"
#include "graphics/gl/cubemaptexture.h"
#include "graphics/gl/drawpass.h"
#include "graphics/gl/rendercontext.h"
#include "graphics/gl/renderoptions.h"
#include "graphics/gl/shaderprogram.h"
#include "graphics/gl/texture3d.h"
#include "objects/base/instance.h"
#include "objects/datamodel.h"
#include "objects/part/basepart.h"
#include "objects/part/part.h"
#include "objects/part/wedgepart.h"
#include "objects/service/workspace.h"
#include "scene.h"

// For now
using namespace graphics::gl;

static std::optional<RenderContext> renderContext;
static std::map<Mesh*, std::shared_ptr<DrawPass>> drawPasses;
static std::shared_ptr<DrawPass> skyboxDrawPass;
static std::shared_ptr<ShaderProgram> partMaterialShader;
static std::shared_ptr<ShaderProgram> skyboxShader;
static std::shared_ptr<Texture3D> studsTexture;
static std::shared_ptr<CubeMapTexture> skyboxTexture;

void scene::setup(int width, int height) {
    renderContext = std::make_optional<RenderContext>();

    // Setup meshes
    internal::setupMeshes(*renderContext);

    partMaterialShader = std::make_shared<ShaderProgram>(
        "assets/shaders/phong.vs", "assets/shaders/phong.fs");
    skyboxShader = std::make_shared<ShaderProgram>("assets/shaders/skybox.vs",
                                                   "assets/shaders/skybox.fs");

    studsTexture =
        std::make_shared<Texture3D>("assets/textures/studs.png", 128, 128, 6);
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

void scene::finish() {
    drawPasses.clear();
    skyboxDrawPass = {};
    skyboxTexture = {};
    studsTexture = {};
    skyboxShader = {};
    partMaterialShader = {};

    internal::cleanupMeshes();

    renderContext = {};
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
            skyboxTexture.get(),
        }
    });
    // clang-format on
}

static void renderParts(const std::shared_ptr<DataModel>& root) {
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
        renderContext->viewport().x, renderContext->viewport().y);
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
            studsTexture.get(),
            skyboxTexture.get(),
        }
    });
    // clang-format on
}

void scene::render(const std::shared_ptr<DataModel>& root) {
    renderContext->clear({ 0.1, 0.1, 0.1, 1 });

    renderSkybox(root);
    renderParts(root);
}

void scene::setViewport(int width, int height) {
    renderContext->setViewport({ width, height });
}

void scene::setShowDebugStats(bool shown) {}