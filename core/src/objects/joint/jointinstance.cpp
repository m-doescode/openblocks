#include <memory>

#include "jointinstance.h"
#include "objectmodel/property.h"
#include "objectmodel/type.h"
#include "objects/part/basepart.h"
#include "objects/service/jointsservice.h"
#include "objects/service/workspace.h"
#include "types/ref.h"

INSTANCE_IMPL(JointInstance)

InstanceType JointInstance::__buildType() {
    return make_instance_type<JointInstance>(
        "JointInstance", INSTANCE_NOTCREATABLE,

        def_property("Part0", &JointInstance::part0, &JointInstance::setPart0,
                     0),
        def_property("Part1", &JointInstance::part1, &JointInstance::setPart1,
                     0),
        def_property("C0", &JointInstance::c0, &JointInstance::setC0, 0),
        def_property("C1", &JointInstance::c1, &JointInstance::setC1, 0));
}

JointInstance::JointInstance() {}

JointInstance::~JointInstance() {}

std::shared_ptr<BasePart>
JointInstance::otherPart(std::shared_ptr<BasePart> part) {
    if (part0() == part) return part1();
    if (part1() == part) return part0();
    return nullptr;
}

void JointInstance::Update() {
    bool valid = isValid();
    if (_wasValid != valid) {
        if (valid) {
            onBecomeValid();
        } else {
            onBecomeInvalid();
        }
    }
    _wasValid = valid;
}

bool JointInstance::isValid() {
    if (workspace() == nullptr &&
        (parent.expired() || !parent.lock()->IsA<JointsService>()))
        return false;

    if (!part0() || part0()->workspace() == nullptr) return false;

    if (!part1() || part1()->workspace() == nullptr) return false;

    return true;
}

static void unlinkJoint(std::shared_ptr<BasePart> part,
                        std::shared_ptr<JointInstance> joint) {
    using iterator = JointInstance::JointMapType::iterator;

    auto [begin, end] = JointInstance::jointMap.equal_range(part);

    for (iterator it = begin; it != end; ++it) {
        if (it->second.lock() == joint) {
            JointInstance::jointMap.erase(it);
            break;
        }
    }
}

void JointInstance::setPart0(std::shared_ptr<BasePart> part) {
    if (part0() == part) return;
    if (part0()) unlinkJoint(part0(), shared<JointInstance>());
    _part0 = {};
    Update(); // Update to remove previous connection

    _part0 = part;
    if (part) jointMap.insert({ part, shared<JointInstance>() });
    Update();
}

void JointInstance::setPart1(std::shared_ptr<BasePart> part) {
    if (part1() == part) return;
    if (part1()) unlinkJoint(part1(), shared<JointInstance>());
    _part1 = {};
    Update(); // Update to remove previous connection

    _part1 = part;
    if (part) jointMap.insert({ part, shared<JointInstance>() });
    Update();
}

void JointInstance::setC0(CFrame frame) {
    _c0 = frame;

    // Do these in subclass VVVV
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