
#include <algorithm>
#include <cmath>
#include <memory>

#include <glm/ext/quaternion_common.hpp>

#include "charactercontroller.h"
#include "common.h"
#include "objects/humanoid.h"
#include "objects/model.h"
#include "objects/part/basepart.h"
#include "objects/part/part.h"
#include "types/vector.h"
#include "utils.h"

INSTANCE_IMPL(CharacterController)

InstanceType CharacterController::__buildType() {
    return make_instance_type<CharacterController>("CharacterController",
                                                   INSTANCE_HIDDEN);
}

nullable std::shared_ptr<physics::PhysicsAssembly>
CharacterController::characterAssembly() {
    if (!character()) return nullptr;
    auto torso = std::dynamic_pointer_cast<BasePart>(
        character()->FindFirstChild("Torso"));
    if (!torso) return nullptr;

    return torso->physicsAssembly();
}

nullable std::shared_ptr<Humanoid> CharacterController::humanoid() {
    if (!character()) return nullptr;
    return character()->FindFirstChildWhichIsA<Humanoid>();
}

void CharacterController::setCharacter(std::shared_ptr<Instance> character) {
    _character = character;
}

void CharacterController::InitService() {
    if (initialized) return;
    initialized = true;
}

void CharacterController::GameTick() {
    auto assembly = characterAssembly();
    if (!assembly) return;

    Vector3 moveByTick;

    if (gWorkspace()->currentCamera.expired()) return;
    auto camera = gWorkspace()->currentCamera.lock();

    Vector3 yMotion = assembly->characterVelocity() * Vector3(0, 1, 0);

    // Jumping
    if (jumping && assembly->characterOnGround()) yMotion += Vector3(0, 50, 0);

    Vector3 groundMotion = assembly->characterGroundVelocity();

    Vector3 zDirection =
        assembly->cframe().Inverse() *
        (camera->cframe.LookVector() * Vector3(1, 0, 1)).Unit();
    Vector3 xDirection =
        assembly->cframe().Inverse() *
        (camera->cframe.RightVector() * Vector3(1, 0, 1)).Unit();

    auto direction = (zDirection * zMotion + xDirection * xMotion);
    if (direction.Magnitude() > 0.0001) direction = direction.Unit();

    assembly->setCharacterVelocity(groundMotion + yMotion +
                                   direction * humanoid()->walkSpeed);

    if (std::abs(zMotion) > 0.0001 || std::abs(xMotion) > 0.0001) {
        // Lerp rotation toward direction
        auto assemblyRot = assembly->characterRotation();
        auto assemblyAngles = assemblyRot.ToEulerAnglesYXZ();
        auto cameraAngles = camera->cframe.ToEulerAnglesYXZ();
        auto targetAngle = cameraAngles.Y() + std::atan(xMotion / zMotion);

        // TODO: Use a better lerp function
        auto finalAngle = std::lerp(assemblyAngles.Y(), targetAngle, 0.5f);
        assembly->setCharacterRotation(
            CFrame::FromEulerAnglesXYZ(Vector3(0, finalAngle, 0)));
    }

    // Is this slow?
    // assembly->setKeepUpright(true);
}

void CharacterController::InputAction(Action action, bool down) {
    auto assembly = characterAssembly();
    if (!assembly) return;

    Vector3 moveByTick;

    if (gWorkspace()->currentCamera.expired()) return;
    auto camera = gWorkspace()->currentCamera.lock();

    Vector3 directionVector;
    switch (action) {
    case Action::FORWARD:
        zMotion += down ? 1 : -1;
        break;
    case Action::BACKWARDS:
        zMotion -= down ? 1 : -1;
        break;
    case Action::RIGHT:
        xMotion += down ? 1 : -1;
        break;
    case Action::LEFT:
        xMotion -= down ? 1 : -1;
        break;
    case Action::JUMP:
        jumping = down;
    }

    zMotion = std::clamp(zMotion, -1.f, 1.f);
    xMotion = std::clamp(xMotion, -1.f, 1.f);
}

void CharacterController::MakeCharacter() {
    auto workspace = dataModel()->GetService<Workspace>();

    auto character = Model::New();
    auto torso = Part::New();
    auto humanoid = Humanoid::New();
    torso->name = "Torso";
    torso->size = Vector3(2, 2, 1);
    torso->cframe = Vector3(0, 5, 0);
    torso->SetParent(character);
    humanoid->SetParent(character);
    character->SetParent(workspace);

    setCharacter(character);
    if (!gWorkspace()->currentCamera.expired()) {
        auto camera = gWorkspace()->currentCamera.lock();
        camera->cframe = CFrame(10, 0, 0);
        camera->cameraSubject = torso;
        camera->mode = Camera::Mode::Orbit;
    }
}
