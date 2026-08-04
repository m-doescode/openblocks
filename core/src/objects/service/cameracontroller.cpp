
#include <algorithm>
#include <memory>

#include "cameracontroller.h"
#include "math_helper.h"
#include "objectmodel/type.h"
#include "objects/datamodel.h"
#include "objects/part/basepart.h"
#include "objects/service/workspace.h"
#include "types/vector.h"

INSTANCE_IMPL(CameraController)

InstanceType CameraController::__buildType() {
    return make_instance_type<CameraController>(
                "CameraController",
                INSTANCE_HIDDEN | INSTANCE_NOTCREATABLE | INSTANCE_SERVICE);
}

void CameraController::InitService() {
    if (initialized) return;
    initialized = true;
}

// This probably should be handled by Camera itself using a signal listener
// Or should it? I don't know
void CameraController::RenderTick() {
    auto cameraw = dataModel()->GetService<Workspace>()->currentCamera;
    if (cameraw.expired()) return;
    auto camera = cameraw.lock();

    if (!camera->cameraSubject.expired()) {
        auto subject = camera->cameraSubject.lock();
        if (subject->IsA<BasePart>()) {
            auto subjectFrame =
                        std::dynamic_pointer_cast<BasePart>(subject)->cframe;

            camera->cframe = camera->cframe - camera->focus.Position() +
                             subjectFrame.Position();
            camera->focus = subjectFrame;
        }
    }

    // Cast ray to find minimum zoom distance that isn't obstructed
    if (camera->mode == Camera::Mode::Orbit &&
        camera->cameraSubject.lock() != nullptr) {
        auto subject2 = std::dynamic_pointer_cast<BasePart>(
                    camera->cameraSubject.lock());
        auto workspace = dataModel()->GetService<Workspace>();

        auto filter = [subject2](std::shared_ptr<BasePart> part) {
            // return part != subject2 && part->canCollide;
            // TODO: Is this correct?
            return part->physicsAssembly() != subject2->physicsAssembly() &&
                   part->canCollide;
        };

        // Note: we exclude the head from ray casts, otherwise it will default
        // at the origin of the head, cause math errors and eventually a crash
        auto result = workspace->CastRayNearest(camera->focus.Position(),
                                                -camera->cframe.LookVector(),
                                                camera->distance, filter);
        auto minDistance = result == std::nullopt ? camera->distance
                                                  : (result->worldPoint -
                                                     camera->focus.Position())
                                                                .Magnitude();

        camera->cframe = camera->cframe.Rotation() + camera->focus.Position() -
                         camera->cframe.LookVector() * minDistance;
    }
}

void CameraController::InputMovement(Direction direction, float deltaTime) {
    auto workspace = dataModel()->GetService<Workspace>();
    auto camera = workspace->GetCamera();

    float speed = this->movementSpeed * deltaTime;
    float zoomSpeed = this->zoomSpeed * deltaTime;

    glm::vec3 targetPos = camera->focus.Position();
    glm::vec3 cameraFront = camera->cframe.LookVector();
    glm::vec3 cameraUp(0, 1, 0);
    Vector3 destPos;

    // Prevent motion while orbiting
    if (!camera->cameraSubject.expired() && direction != Direction::IN &&
        direction != Direction::OUT)
        return;

    switch (direction) {
    case Direction::FORWARD:
        targetPos += speed * cameraFront;
        break;
    case Direction::BACKWARDS:
        targetPos -= speed * cameraFront;
        break;
    case Direction::LEFT:
        targetPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * speed;
        break;
    case Direction::RIGHT:
        targetPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * speed;
        break;
    case Direction::UP:
        targetPos += cameraUp * speed;
        break;
    case Direction::DOWN:
        targetPos -= cameraUp * speed;
        break;

    case Direction::IN:
        camera->distance -= zoomSpeed;
        break;
    case Direction::OUT:
        camera->distance += zoomSpeed;
        break;
    }

    camera->distance = std::clamp(camera->distance, 0.001f, 50.f);
    // TODO: Add third person orbiting as well
    camera->cframe = camera->cframe - camera->focus.Position() + targetPos;
    camera->focus = camera->focus.Rotation() + targetPos;
}

void CameraController::InputRotation(float deltaX, float deltaY) {
    auto workspace = dataModel()->GetService<Workspace>();
    auto camera = workspace->GetCamera();

    deltaX *= this->mouseSensitivity;
    deltaY *= this->mouseSensitivity;

    float dist = (camera->cframe.Position() - camera->focus.Position())
                             .Magnitude();
    float pitch = camera->pitch, yaw = camera->yaw;

    yaw += -deltaX;
    pitch += -deltaY;

    // Prevent world flipping if pitch exceeds 90deg
    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

    camera->pitch = pitch, camera->yaw = yaw;
    Vector3 eulerAngles = Vector3(deg2rad(pitch), deg2rad(yaw), 0);
    CFrame angledFrame = CFrame::FromEulerAnglesYXZ(eulerAngles);

    Vector3 pos = camera->focus.Position() - angledFrame.LookVector() * dist;

    camera->cframe = CFrame(pos, camera->focus.Position(), Vector3(0, 1, 0));
}
