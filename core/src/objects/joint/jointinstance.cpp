#include <memory>

#include "jointinstance.h"
#include "objectmodel/property.h"
#include "objectmodel/type.h"
#include "objects/datamodel.h"
#include "objects/part/basepart.h"
#include "objects/service/jointsservice.h"
#include "objects/service/workspace.h"
#include "types/ref.h"

INSTANCE_IMPL(JointInstance)

InstanceType JointInstance::__buildType() {
    return make_instance_type<JointInstance>(
        "JointInstance", INSTANCE_NOTCREATABLE,

        def_property("Part0", &JointInstance::part0, 0,
                     &JointInstance::onUpdated),
        def_property("Part1", &JointInstance::part1, 0,
                     &JointInstance::onUpdated),
        def_property("C0", &JointInstance::c0, 0, &JointInstance::onUpdated),
        def_property("C1", &JointInstance::c1, 0, &JointInstance::onUpdated));
}

JointInstance::JointInstance() {}

JointInstance::~JointInstance() {}

void JointInstance::OnAncestryChanged(nullable std::shared_ptr<Instance>,
                                      nullable std::shared_ptr<Instance>) {
    Update();
}

void JointInstance::OnPartParamsUpdated() {}

void JointInstance::OnPhysicsStep(float deltaTime) {}

bool JointInstance::isDrivenJoint() { return false; }

void JointInstance::Update() {
    // TODO: (tgr) Physics refactor
}

nullable std::shared_ptr<Workspace>
JointInstance::workspaceOfPart(std::shared_ptr<BasePart> part) {
    return part->workspace();
}