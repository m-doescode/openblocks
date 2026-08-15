#include "camera.h"
#include "math_helper.h"
#include "objectmodel/property.h"
#include "objectmodel/type.h"

INSTANCE_IMPL(Camera)

InstanceType Camera::__buildType() {
    return make_instance_type<Camera>(
                "Camera", set_explorer_icon("camera"),

                def_property("Focus", &Camera::focus, 0, &Camera::onChanged),
                def_property("CFrame", &Camera::cframe, 0, &Camera::onChanged),
                def_property("CameraSubject", &Camera::cameraSubject),
                def_property("FieldOfView", &Camera::fieldOfView));
}

void Camera::onChanged(std::string name, Value oldValue, Value newValue) {
    UpdateView();
}

void Camera::UpdateView() {
    // Reset zoom
    if ((cframe.Position() - focus.Position()).Magnitude() < 0.0001)
        cframe = CFrame(focus.Position() - Vector3(0, 0, 0.0002),
                        focus.Position());

    cframe = CFrame(cframe.Position(), focus.Position());
    Vector3 angles = cframe.ToEulerAnglesYXZ();
    yaw = rad2deg(angles.Y()), pitch = rad2deg(angles.X());
    distance = (cframe.Position() - focus.Position()).Magnitude();
}

glm::mat4 Camera::GetCameraPerspective(float screenWidth, float screenHeight) {
    glm::mat4 projection = glm::perspective(
                glm::radians(fieldOfView),
                (float)screenWidth / (float)screenHeight, 0.1f, 1000.0f);
    return projection;
}

// See also in renderer.cpp
glm::mat4 Camera::getCameraLookAt() {
    // TODO: CFrame math is *completely* broken, this is just a workaround
    return glm::lookAt((glm::vec3)cframe.Position(),
                       (glm::vec3)(cframe.Position() + cframe.LookVector()),
                       (glm::vec3)cframe.UpVector());
}

Vector3 Camera::GetScreenDirection(glm::vec2 screenPos, glm::vec2 screenSize) {
    // Adapted from
    // https://stackoverflow.com/q/41898673/16255372
    float x = 2 * screenPos.x / screenSize.x - 1.f;
    float y = 2 * screenPos.y / screenSize.y - 1.f;

    Vector3 ray = { x, -y, 1.f };

    glm::mat3 projection = GetCameraPerspective(screenSize.x, screenSize.y);
    ray = (glm::vec3)ray * glm::inverse(projection);

    glm::mat3 view = getCameraLookAt();
    ray = (glm::vec3)ray * glm::transpose(glm::inverse(view));
    ray = ray.Unit();

    return ray;
}