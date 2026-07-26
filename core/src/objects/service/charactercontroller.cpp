
#include <memory>

#include "charactercontroller.h"
#include "common.h"
#include "objects/model.h"
#include "objects/part/basepart.h"
#include "objects/part/part.h"
#include "types/vector.h"

INSTANCE_IMPL(CharacterController)

InstanceType CharacterController::__buildType() {
    return make_instance_type<CharacterController>("CharacterController",
                                                   INSTANCE_HIDDEN);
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
    if (!character())
        return;
    auto torso = std::dynamic_pointer_cast<BasePart>(
        character()->FindFirstChild("Torso"));
    if (!torso || !torso->physicsAssembly())
        return;

    auto assembly = torso->physicsAssembly();

    // Is this slow?
    assembly->setKeepUpright(true);
}

void CharacterController::InputMovement(Action direction, float deltaTime) {}

void CharacterController::MakeCharacter() {
    auto character = Model::New();
    auto torso = Part::New();
    torso->size = Vector3(2, 2, 1);
    torso->cframe = Vector3(0, 5, 0);
    torso->SetParent(character);
    character->SetParent(gWorkspace());

    setCharacter(character);
    if (!gWorkspace()->currentCamera.expired())
        gWorkspace()->currentCamera.lock()->cameraSubject = torso;
}
