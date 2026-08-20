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

                def_property("Part0", &JointInstance::part0,
                             &JointInstance::setPart0, 0,
                             &JointInstance::onUpdated),
                def_property("Part1", &JointInstance::part1,
                             &JointInstance::setPart1, 0,
                             &JointInstance::onUpdated),
                def_property("C0", &JointInstance::c0, &JointInstance::setC0, 0,
                             &JointInstance::onUpdated),
                def_property("C1", &JointInstance::c1, &JointInstance::setC1, 0,
                             &JointInstance::onUpdated));
}

JointInstance::JointInstance() {}

JointInstance::~JointInstance() {}

nullable std::shared_ptr<BasePart>
JointInstance::other(notnull std::shared_ptr<BasePart> part) {
    if (!_part0.expired() && _part0.lock() == part)
        return _part1.expired() ? nullptr : _part1.lock();
    if (!_part1.expired() && _part1.lock() == part)
        return _part0.expired() ? nullptr : _part0.lock();
    return nullptr;
}

bool JointInstance::isValid() {
    if (workspace() == nullptr &&
        (parent.expired() || !parent.lock()->IsA<JointsService>()))
        return false;

    if (_part0.expired() || _part0.lock()->workspace() == nullptr) return false;

    if (_part1.expired() || _part1.lock()->workspace() == nullptr) return false;

    return true;
}

void JointInstance::setActive(bool value) {
    auto prev = _active;
    _active = value;
    Update("Active", Value::from(prev), Value::from(value));
}

nullable std::shared_ptr<Workspace> JointInstance::jointWorkspace2() {
    if (workspace() != nullptr) return workspace();

    if (GetParent() != nullptr && GetParent()->IsA<JointsService>())
        return dataModel()->GetService<Workspace>();

    return nullptr;
}

void JointInstance::setPart0(std::shared_ptr<BasePart> part) {
    if (!_part0.expired()) _part0.lock()->untrackJoint(shared<JointInstance>());
    _part0 = {};
    OnBecomeInvalid();

    _part0 = part;
    if (part != nullptr) part->trackJoint(shared<JointInstance>());
    if (isValid()) {
        OnBecomeValid();
        lastValid = true;
    }
}

void JointInstance::setPart1(std::shared_ptr<BasePart> part) {
    if (!_part1.expired()) _part1.lock()->untrackJoint(shared<JointInstance>());
    _part1 = {};
    OnBecomeInvalid();

    _part1 = part;
    if (part != nullptr) part->trackJoint(shared<JointInstance>());
    if (isValid()) {
        OnBecomeValid();
        lastValid = true;
    }
}

void JointInstance::setC0(CFrame frame) {
    _c0 = frame;
    // if (part0() != nullptr) part0()->physicsAssembly()->reposeShapes();
}

void JointInstance::setC1(CFrame frame) {
    _c1 = frame;
    // if (part0() != nullptr) part0()->physicsAssembly()->reposeShapes();
}

void JointInstance::OnAncestryChanged(nullable std::shared_ptr<Instance>,
                                      nullable std::shared_ptr<Instance>) {
    Update();
}

void JointInstance::OnPartParamsUpdated() {}

void JointInstance::OnPhysicsStep(float deltaTime) {}

bool JointInstance::isDrivenJoint() { return false; }

void JointInstance::Update(std::string property, Value prev, Value next) {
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