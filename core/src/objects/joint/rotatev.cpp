#include "objects/part/basepart.h" // IWYU pragma: keep
#include "objects/service/workspace.h"
#include "rotatev.h"

INSTANCE_IMPL(RotateV)

InstanceType RotateV::__buildType() {
    return make_instance_type<RotateV, JointInstance>("RotateV");
}

RotateV::~RotateV() {}

static CFrame XYZToZXY(glm::vec3(0, 0, 0), -glm::vec3(1, 0, 0),
                       glm::vec3(0, 0, 1));

void RotateV::OnPartParamsUpdated() {
    float vel = _part0.lock()->GetSurfaceParamB(-c0().LookVector().Unit()) * 6.28;

    // TODO: (tgr) Physics refactor
    // this->joint.setAngularVelocity(vel);
}