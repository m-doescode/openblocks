
#include <algorithm>
#include <cmath>
#include <memory>

#include <glm/ext/quaternion_common.hpp>

#include "charactercontroller.h"
#include "common.h"
#include "objects/humanoid.h"
#include "objects/joint/motor6d.h"
#include "objects/model.h"
#include "objects/part/basepart.h"
#include "objects/part/part.h"
#include "types/vector.h"

INSTANCE_IMPL(CharacterController)

InstanceType CharacterController::__buildType() {
    return make_instance_type<CharacterController>(
                "CharacterController",
                INSTANCE_HIDDEN | INSTANCE_NOTCREATABLE | INSTANCE_SERVICE);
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
    // auto assembly = characterAssembly();
    // if (!assembly) return;

    // Vector3 moveByTick;

    // if (gWorkspace()->currentCamera.expired()) return;
    // auto camera = gWorkspace()->currentCamera.lock();

    // Vector3 yMotion = assembly->characterVelocity() * Vector3(0, 1, 0);

    // // Jumping
    // if (jumping && assembly->characterOnGround()) yMotion += Vector3(0, 50, 0);

    // Vector3 groundMotion = assembly->characterGroundVelocity();

    // Vector3 zDirection =
    //             assembly->cframe().Inverse() *
    //             (camera->cframe.LookVector() * Vector3(1, 0, 1)).Unit();
    // Vector3 xDirection =
    //             assembly->cframe().Inverse() *
    //             (camera->cframe.RightVector() * Vector3(1, 0, 1)).Unit();

    // auto direction = (zDirection * zMotion + xDirection * xMotion);
    // if (direction.Magnitude() > 0.0001) direction = direction.Unit();

    // assembly->setCharacterVelocity(groundMotion + yMotion +
    //                                direction * humanoid()->walkSpeed);

    // if (std::abs(zMotion) > 0.0001 || std::abs(xMotion) > 0.0001) {
    //     // Lerp rotation toward direction
    //     Vector3 currentDirection = assembly->characterRotation().LookVector();
    //     Vector3 targetDirection =
    //                 (zDirection * zMotion + xDirection * xMotion).Unit();
    //     Vector3 lerped = currentDirection.Lerp(targetDirection, 0.5f);
    //     assembly->setCharacterRotation(CFrame({}, lerped, Vector3(0, 1, 0)));
    // }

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

    // Body parts
    auto head = Part::New();
    head->name = "Head";
    head->size = Vector3(2, 1, 1);
    head->cframe = Vector3(0, 6.5, 0);
    head->SetParent(character);
    auto leftArm = Part::New();
    leftArm->name = "Left Arm";
    leftArm->size = Vector3(1, 2, 1);
    leftArm->cframe = Vector3(-1.5, 5, 0);
    leftArm->SetParent(character);
    auto rightArm = Part::New();
    rightArm->name = "Right Arm";
    rightArm->size = Vector3(1, 2, 1);
    rightArm->cframe = Vector3(1.5, 5, 0);
    rightArm->SetParent(character);
    auto leftLeg = Part::New();
    leftLeg->name = "Left Leg";
    leftLeg->size = Vector3(1, 2, 1);
    leftLeg->cframe = Vector3(-0.5, 3, 0);
    leftLeg->SetParent(character);
    auto rightLeg = Part::New();
    rightLeg->name = "Right Leg";
    rightLeg->size = Vector3(1, 2, 1);
    rightLeg->cframe = Vector3(0.5, 3, 0);
    rightLeg->SetParent(character);

    // Joints
    // TODO: replace with m6d
    auto neck = Motor6D::New();
    neck->name = "Neck";
    neck->setPart0(torso);
    neck->setPart1(head);
    neck->SetParent(torso);
    auto leftShoulder = Motor6D::New();
    leftShoulder->name = "LeftShoulder";
    leftShoulder->setPart0(torso);
    leftShoulder->setPart1(leftArm);
    leftShoulder->SetParent(torso);
    auto rightShoulder = Motor6D::New();
    rightShoulder->name = "RightShoulder";
    rightShoulder->setPart0(torso);
    rightShoulder->setPart1(rightArm);
    rightShoulder->SetParent(torso);
    auto leftHip = Motor6D::New();
    leftHip->name = "LeftHip";
    leftHip->setPart0(torso);
    leftHip->setPart1(leftLeg);
    leftHip->SetParent(torso);
    auto rightHip = Motor6D::New();
    rightHip->name = "RightHip";
    rightHip->setPart0(torso);
    rightHip->setPart1(rightLeg);
    rightHip->SetParent(torso);

    character->SetParent(workspace);

    setCharacter(character);
    if (!gWorkspace()->currentCamera.expired()) {
        auto camera = gWorkspace()->currentCamera.lock();
        camera->cframe = CFrame(10, 0, 0);
        camera->cameraSubject = torso;
        camera->mode = Camera::Mode::Orbit;
    }
}
