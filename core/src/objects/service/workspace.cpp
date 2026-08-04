#include <memory>

#include "objectmodel/property.h"
#include "objectmodel/type.h"
#include "objects/base/instance.h"
#include "objects/datamodel.h"
#include "objects/joint/jointinstance.h"
#include "objects/part/basepart.h"
#include "objects/service/jointsservice.h"
#include "physics/world.h"
#include "types/ref.h"
#include "workspace.h"

INSTANCE_IMPL(Workspace)

InstanceType Workspace::__buildType() {
    return make_instance_type<Workspace>(
                "Workspace", INSTANCE_SERVICE | INSTANCE_NOTCREATABLE,
                set_explorer_icon("workspace"),
                def_property("FallenPartsDestroyHeight",
                             &Workspace::fallenPartsDestroyHeight),
                def_property("CurrentCamera", &Workspace::currentCamera));
}

Workspace::Workspace() : _physicsWorld(physics::PhysicsWorld::create()) {}

Workspace::~Workspace() = default;

void Workspace::InitService() {
    if (initialized) return;
    initialized = true;

    // Create meshes
    // WedgePart::createWedgeShape(physicsCommon);
}

void Workspace::OnRun() {
    // Make joints
    for (auto&& it : this->GetDescendants()) {
        if (!it->IsA<BasePart>()) continue;
        std::shared_ptr<BasePart> part = it->CastTo<BasePart>().expect();
        part->MakeJoints();
    }

    // Activate all joints
    for (auto&& obj : this->GetDescendants()) {
        if (!obj->IsA<JointInstance>()) continue;
        std::shared_ptr<JointInstance> joint =
                    obj->CastTo<JointInstance>().expect();
        joint->UpdateProperty("Part0");
    }

    for (auto obj : dataModel()->GetService<JointsService>()->GetChildren()) {
        if (!obj->IsA<JointInstance>()) continue;
        std::shared_ptr<JointInstance> joint =
                    obj->CastTo<JointInstance>().expect();
        joint->UpdateProperty("Part0");
    }
}

void Workspace::PhysicsStep(float deltaTime) {
    _physicsWorld->Step(deltaTime);

    // TODO: (tgr) Physics refactor
    // for (std::shared_ptr<BasePart> part : physicsWorld->getSimulatedBodies())
    // {
    //     // Destroy fallen parts
    //     if (part->cframe.Position().Y() < this->fallenPartsDestroyHeight) {
    //         auto parent = part->GetParent();
    //         part->Destroy();

    //         // If the parent of the part is a Model, destroy it too
    //         if (parent != nullptr && parent->IsA("Model"))
    //             parent->Destroy();
    //     }
    // }
}

std::optional<const physics::RaycastResult>
Workspace::CastRayNearest(Vector3 point, Vector3 rotation, float maxLength,
                          physics::RaycastPartFilter filter) {
    return _physicsWorld->CastRayNearest(point, rotation, maxLength, filter);
}

std::vector<std::shared_ptr<Instance>> Workspace::CastFrustum(Frustum frustum) {
    // TODO: Use the physics subsystem for this, because it's much more
    // efficient
    std::vector<std::shared_ptr<Instance>> parts;

    for (auto&& it : this->GetDescendants()) {
        if (!it->IsA<BasePart>()) continue;
        std::shared_ptr<BasePart> part =
                    std::dynamic_pointer_cast<BasePart>(it);

        if (!part->locked &&
            frustum.checkAABB(part->position(), part->GetAABB())) {
            parts.push_back(part);
        }
    }

    return parts;
}

std::shared_ptr<Camera> Workspace::GetCamera() {
    if (this->currentCamera.expired()) {
        auto camera = Camera::New();
        camera->SetParent(shared<Workspace>());
        this->currentCamera = camera;
    }

    return this->currentCamera.lock();
}