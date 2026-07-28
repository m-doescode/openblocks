
#include <memory>

#include "charactercontroller.h"
#include "common.h"
#include "logger.h"
#include "objects/humanoid.h"
#include "objects/model.h"
#include "objects/part/basepart.h"
#include "objects/part/part.h"
#include "types/vector.h"

INSTANCE_IMPL(CharacterController)

InstanceType CharacterController::__buildType() {
    return make_instance_type<CharacterController>("CharacterController",
                                                   INSTANCE_HIDDEN);
}

nullable std::shared_ptr<physics::PhysicsAssembly>
CharacterController::characterAssembly() {
    if (!character())
        return nullptr;
    auto torso = std::dynamic_pointer_cast<BasePart>(
        character()->FindFirstChild("Torso"));
    if (!torso)
        return nullptr;

    return torso->physicsAssembly();
}

void CharacterController::setCharacter(std::shared_ptr<Instance> character) {
    _character = character;
}

void CharacterController::InitService() {
    if (initialized)
        return;
    initialized = true;
}

void CharacterController::GameTick() {
    auto assembly = characterAssembly();
    if (!assembly)
        return;

    // Is this slow?
    // assembly->setKeepUpright(true);
}

void CharacterController::InputMovement(Action direction, float deltaTime) {
    auto assembly = characterAssembly();
    if (!assembly)
        return;

    Vector3 moveByTick;

    if (gWorkspace()->currentCamera.expired())
        return;
    auto camera = gWorkspace()->currentCamera.lock();

    if (direction == Action::FORWARD) {
        // auto worldMove = camera->cframe.LookVector() * Vector3(1, 0, 1);
        // moveByTick = assembly->cframe().Inverse() * worldMove;
        moveByTick = Vector3(4, 0, 0);
    }

    assembly->addImpulse(moveByTick);
}

void CharacterController::MakeCharacter() {
    auto character = Model::New();
    auto torso = Part::New();
    auto humanoid = Humanoid::New();
    torso->name = "Torso";
    torso->size = Vector3(2, 2, 1);
    torso->cframe = Vector3(0, 5, 0);
    torso->SetParent(character);
    humanoid->SetParent(character);
    character->SetParent(gWorkspace());

    setCharacter(character);
    if (!gWorkspace()->currentCamera.expired()) {
        auto camera = gWorkspace()->currentCamera.lock();
        camera->cameraSubject = torso;
        camera->mode = Camera::Mode::Orbit;
    }
}
