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

nullable std::shared_ptr<BasePart>
JointInstance::other(notnull std::shared_ptr<BasePart> part) {
    if (!part0.expired() && part0.lock() == part)
        return part1.expired() ? nullptr : part1.lock();
    if (!part1.expired() && part1.lock() == part)
        return part0.expired() ? nullptr : part0.lock();
    return nullptr;
}

bool JointInstance::isValid() {
    if (workspace() == nullptr &&
        (parent.expired() || !parent.lock()->IsA<JointsService>()))
        return false;

    if (part0.expired() || part0.lock()->workspace() == nullptr)
        return false;

    if (part1.expired() || part1.lock()->workspace() == nullptr)
        return false;

    return true;
}

void JointInstance::OnAncestryChanged(nullable std::shared_ptr<Instance>,
                                      nullable std::shared_ptr<Instance>) {
    Update();
}

void JointInstance::OnPartParamsUpdated() {}

void JointInstance::OnPhysicsStep(float deltaTime) {}

bool JointInstance::isDrivenJoint() { return false; }

void JointInstance::Update() {
    if (isValid() != lastValid) {
        if (isValid())
            OnBecomeValid();
        else
            OnBecomeInvalid();
    }
    lastValid = isValid();
}

nullable std::shared_ptr<Workspace>
JointInstance::workspaceOfPart(std::shared_ptr<BasePart> part) {
    return part->workspace();
}

void JointInstance::OnBecomeValid() { /* Stub */ }
void JointInstance::OnBecomeInvalid() { /* Stub */ }