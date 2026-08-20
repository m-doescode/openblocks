#include <memory>

#include "objects/datamodel.h"
#include "objects/joint/jointinstance.h"
#include "objects/part/basepart.h" // IWYU pragma: keep
#include "objects/service/workspace.h"
#include "snap.h"
#include "types/cframe.h"

INSTANCE_IMPL(Snap)

InstanceType Snap::__buildType() {
    return make_instance_type<Snap, JointInstance>("Snap");
}

Snap::~Snap() {}

void Snap::buildJoint() {
    std::shared_ptr<Workspace> workspace = workspaceOfPart(_part0.lock());

    // Update Part1's rotation and cframe prior to creating the joint as
    // reactphysics3d locks rotation based on how it used to be rather than
    // specifying an anchor rotation, so whatever.
    CFrame newFrame = _part0.lock()->cframe * (c0() * c1().Inverse());
    _part1.lock()->cframe = newFrame;

    // TODO: (tgr) Physics refactor
    // PhysFixedJointInfo jointInfo(c0, c1);
    // this->joint = workspace->CreateJoint(jointInfo, part0.lock(),
    // part1.lock());
    jointWorkspace = workspace;
}