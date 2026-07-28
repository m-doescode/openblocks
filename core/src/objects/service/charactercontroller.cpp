
#include <cmath>
#include <memory>

#include <glm/ext/quaternion_common.hpp>

#include "charactercontroller.h"
#include "common.h"
#include "logger.h"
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

    // Is this slow?
    // assembly->setKeepUpright(true);
}

void CharacterController::InputMovement(Action action, float deltaTime) {
    auto assembly = characterAssembly();
    if (!assembly) return;

    Vector3 moveByTick;

    if (gWorkspace()->currentCamera.expired()) return;
    auto camera = gWorkspace()->currentCamera.lock();

    if (action == Action::JUMP) {
        assembly->setCharacterVelocity(Vector3(0, 100, 0));
    } else {
        Vector3 directionVector;
        switch (action) {
        case Action::FORWARD:
            directionVector = camera->cframe.LookVector();
            break;
        case Action::BACKWARDS:
            directionVector = -camera->cframe.LookVector();
            break;
        case Action::RIGHT:
            directionVector = camera->cframe.RightVector();
            break;
        case Action::LEFT:
            directionVector = -camera->cframe.RightVector();
            break;
        default:
            util::unreachable();
        }

        auto worldMove = (directionVector * Vector3(1, 0, 1)).Unit();
        moveByTick = assembly->cframe().Inverse() * worldMove;

        assembly->setCharacterVelocity(moveByTick * humanoid()->walkSpeed);

        // Lerp rotation toward direction
        Vector3 curAngles = assembly->characterRotation().ToEulerAnglesXYZ();
        float targetRotY = camera->cframe.ToEulerAnglesXYZ().Y();
        float currentRotY = curAngles.Y();
        float newRotY = std::lerp(currentRotY, targetRotY, 0.5f);

        assembly->setCharacterRotation(CFrame::FromEulerAnglesXYZ(
            Vector3(curAngles.X(), curAngles.Y(), curAngles.Z())));
    }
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
