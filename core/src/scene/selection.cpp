#include <memory>

#include "graphics/gl/drawpass.h"
#include "graphics/gl/mesh.h"
#include "graphics/gl/rendercontext.h"
#include "graphics/gl/shaderprogram.h"
#include "math_helper.h"
#include "objects/datamodel.h"
#include "objects/part/basepart.h"
#include "objects/service/selection.h"
#include "objects/service/workspace.h"
#include "partselection.h"
#include "scene/defaultmesh.h"
#include "scene/internal.h"
#include "selection.h"

using namespace graphics::gl;
using scene::internal::renderContext;

static std::shared_ptr<DrawPass> outlinePass;
static std::shared_ptr<ShaderProgram> outlineShader;

void scene::internal::setUpSelection() {
    outlineShader = std::make_shared<ShaderProgram>(
        "assets/shaders/outline.vs", "assets/shaders/outline.fs");
    outlinePass = std::make_shared<DrawPass>();
    outlinePass->setMesh(*internal::outlineMesh);
}

void scene::internal::finishSelection() {}

void scene::internal::renderSelection(const std::shared_ptr<DataModel>& root) {
    // glDepthMask(GL_TRUE);
    // glEnable(GL_CULL_FACE);
    // glCullFace(GL_BACK);
    // glEnable(GL_BLEND);
    // glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

    auto workspace = root->GetService<Workspace>();
    auto selection = root->GetService<Selection>();
    auto camera = workspace->GetCamera();

    auto viewportWidth = renderContext->viewport().x,
         viewportHeight = renderContext->viewport().y;

    // view/projection transformations
    glm::mat4 projection =
        camera->GetCameraPerspective(viewportWidth, viewportHeight);
    glm::mat4 view = camera->getCameraLookAt();
    auto viewPos = camera->cframe.Position();

    glm::vec3 min, max;
    bool first = true;

    for (auto inst : selection->Get()) {
        if (inst->GetType() != BasePart::Type()) continue;
        std::shared_ptr<BasePart> part =
            std::dynamic_pointer_cast<BasePart>(inst);

        if (first) min = part->position(), max = part->position();
        first = false;

        Vector3 aabbSize = part->GetAABB();
        expandAABB(min, max, part->position() - aabbSize / 2.f);
        expandAABB(min, max, part->position() + aabbSize / 2.f);

        glm::mat4 model = part->cframe;
        model = glm::scale(model, (glm::vec3)part->size + glm::vec3(0.2));

        // clang-format off
        outlinePass->render(*outlineShader, {
            { "projection", projection },
            { "view", view },
            { "viewPos", viewPos },
            { "color", glm::vec3 {0.204, 0.584, 0.922} },
            
            { "model", model },
            { "scale", part->size + glm::vec3(0.1) },
            { "thickness", 0.4f },
        }, {
            .depthTest = true,
            .depthMask = true,
            .blending = true,
            .cullFace = graphics::gl::RenderOptions::BackFace,
            .multisampling = true,
            .textures = {}
        });
        // clang-format on
    }

    // Render AABB of selected parts
    PartSelection selectionAssembly = PartSelection::FromSelection(selection);
    if (selectionAssembly.size() == Vector3()) return;
    glm::vec3 outlineSize = selectionAssembly.bounds();
    glm::vec3 outlinePos = selectionAssembly.assemblyOrigin().Position();

    glm::mat4 model = glm::translate(glm::mat4(1.0f), outlinePos);
    model = glm::scale(model, outlineSize + glm::vec3(0.1));

    // clang-format off
    outlinePass->render(*outlineShader, {
        { "projection", projection },
        { "view", view },
        { "viewPos", viewPos },
        { "color", glm::vec3 {0.204, 0.584, 0.922} },
        
        { "model", model },
        { "scale", outlineSize + glm::vec3(0.05) },
        { "thickness", 0.2f },
    }, {
        .depthTest = true,
        .depthMask = true,
        .blending = true,
        .cullFace = graphics::gl::RenderOptions::BackFace,
        .multisampling = true,
        .textures = {}
    });
    // clang-format on
}
