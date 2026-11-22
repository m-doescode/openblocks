#include "objects/part/basepart.h" // IWYU pragma: keep
#include "objects/service/workspace.h"
#include "rotate.h"

INSTANCE_IMPL(Rotate)

InstanceType Rotate::__buildType() {
    return make_instance_type<Rotate, JointInstance>("Rotate");
}

Rotate::~Rotate() {}

static CFrame XYZToZXY(glm::vec3(0, 0, 0), -glm::vec3(1, 0, 0),
                       glm::vec3(0, 0, 1));