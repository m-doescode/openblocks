#include <algorithm>
#include <iterator>
#include <memory>
#include <set>
#include <vector>

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/AllowedDOFs.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/MotionType.h>
#include <Jolt/Physics/Character/Character.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CylinderShape.h>
#include <Jolt/Physics/Collision/Shape/MutableCompoundShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>
#include <Jolt/Physics/Collision/Shape/ScaledShape.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/Shape/SubShapeID.h>
#include <Jolt/Physics/EActivation.h>

#include "assembly.h"
#include "convert.h"
#include "enum/part.h"
#include "layers.h"
#include "logger.h"
#include "math_helper.h"
#include "objects/joint/jointinstance.h"
#include "objects/part/basepart.h"
#include "objects/part/part.h"
#include "objects/part/wedgepart.h"
#include "physics/impl/jolt/shapes.h"
#include "physics/impl/jolt/world.h"

// #define OB_ASSEMBLY_DEBUG

using namespace physics;
using namespace physics::jolt;

std::vector<std::shared_ptr<BasePart>>
rawSetToSmartPtrVec(std::set<BasePart*>& set) {
    std::vector<std::shared_ptr<BasePart>> vec;
    std::transform(set.begin(), set.end(), std::back_inserter(vec),
                   [](auto& it) { return it->template shared<BasePart>(); });
    return vec;
}

template <typename _Type, template <typename> class _Container>
void eraseIfFound(_Container<_Type>& container, const _Type& key) {
    auto it = std::find(container.begin(), container.end(), key);
    if (it == container.end()) return;
    container.erase(it);
}

// Makes a shape for a part
static JPH::Shape* makeShape(std::shared_ptr<BasePart> basePart,
                             uint64_t userData = 0) {
    if (std::shared_ptr<Part> part =
                    std::dynamic_pointer_cast<Part>(basePart)) {
        switch (part->shape) {
        case PartType::Block: {
            auto shape = new JPH::BoxShape(convert<JPH::Vec3>(part->size / 2.f),
                                           JPH::cDefaultConvexRadius);
            shape->SetUserData(userData);
            return shape;
        }
        case PartType::Ball: {
            auto shape = new JPH::SphereShape(glm::min(part->size.X(),
                                                       part->size.Y(),
                                                       part->size.Z()) /
                                              2.f);
            shape->SetUserData(userData);
            return shape;
        }
        case PartType::Cylinder:
            auto innerShape = new JPH::CylinderShape(
                        part->size.X() / 2.f,
                        glm::min(part->size.Z(), part->size.Y()) / 2.f);
            innerShape->SetUserData(userData);
            return new JPH::RotatedTranslatedShape(
                        JPH::Vec3(),
                        JPH::Quat::sEulerAngles(
                                    JPH::Vec3(0, 0, JPH::JPH_PI * 0.5)),
                        innerShape);
        }
    }
    // TODO: Re-add support for wedges
    else if (std::shared_ptr<WedgePart> part =
                         std::dynamic_pointer_cast<WedgePart>(basePart)) {
        auto innerShape = createWedgeShape();
        innerShape->SetUserData(userData);
        return new JPH::ScaledShape(innerShape,
                                    convert<JPH::Vec3>(part->size / 2.f));
    }
    return nullptr;
}

PhysicsAssemblyImpl::PhysicsAssemblyImpl(PhysicsWorldImpl* world)
    : _world(world), _world_weak(std::dynamic_pointer_cast<PhysicsWorldImpl>(
                                 world->shared_from_this())),
      physChar(nullptr) {}

PhysicsAssemblyImpl::~PhysicsAssemblyImpl() {
    if (!_world_weak.expired()) {
        if (physChar) {
            physChar->RemoveFromPhysicsSystem();
            _world->RemoveCharacter(physChar);
            delete physChar;
        } else {
            JPH::BodyInterface& intf = _world->system()->GetBodyInterface();
            intf.RemoveBody(bodyId);
            intf.DestroyBody(bodyId);
        }
    }
}

void PhysicsAssemblyImpl::build(
            std::vector<std::shared_ptr<BasePart>> parts,
            std::shared_ptr<BasePart> rootPart,
            std::vector<std::shared_ptr<JointInstance>> internalJoints) {
#ifdef OB_ASSEMBLY_DEBUG
    Logger::debug("Building assembly. Root: {}", rootPart->name);
    for (auto& part : parts) {
        Logger::debug("  -- {}", part->name);
    }
#endif

    // Perform different logic if this is a character assembly
    bool isCharacter =
                rootPart->name == "Torso" && rootPart->GetParent() != nullptr &&
                rootPart->GetParent()->FindFirstChildWhichIsA("Humanoid") !=
                            nullptr;

    // Currently, we don't split bodies made up of multiple anchored parts. This
    // is probably okay (?)
    bool anchored = std::any_of(parts.begin(), parts.end(),
                                [](auto& part) { return part->anchored; });

    auto motionType =
                anchored ? JPH::EMotionType::Static : JPH::EMotionType::Dynamic;
    auto objectLayer = anchored ? Layers::ANCHORED : Layers::DYNAMIC;

    JPH::BodyInterface& intf = _world->system()->GetBodyInterface();

    JPH::MutableCompoundShapeSettings compoundShapeSettings;

    // Create and add shape for all parts
    for (auto& part : parts) {
        JPH::Shape* shape =
                    makeShape(part, reinterpret_cast<uint64_t>(part.get()));

        CFrame localFrame = rootPart->cframe.Inverse() * part->cframe;
        // Note: The user data parameter in this function is deceptive, because
        // it is actually different from the one set within shapes
        compoundShapeSettings.AddShape(
                    convert<JPH::Vec3>(localFrame.Position()),
                    convert<JPH::Quat>(localFrame), shape);
        offsets[part.get()] = localFrame;
        members.push_back(part.get());
        setAssembly(part, shared_from_this());
    }

    auto compoundShape = compoundShapeSettings.Create();

    if (compoundShape.HasError()) {
        Logger::fatalError("Error while creating compound shape: {}",
                           compoundShape.GetError());
    }

    if (!isCharacter) {
        JPH::BodyCreationSettings bodySettings(
                    compoundShape.Get(),
                    convert<JPH::Vec3>(rootPart->position()),
                    convert<JPH::Quat>(rootPart->cframe), motionType,
                    objectLayer);
        bodySettings.mLinearVelocity = convert<JPH::Vec3>(rootPart->velocity);
        bodySettings.mAngularVelocity =
                    convert<JPH::Vec3>(rootPart->rotVelocity);

        this->bodyId = intf.CreateAndAddBody(bodySettings,
                                             JPH::EActivation::Activate);
        intf.SetUserData(bodyId, reinterpret_cast<uint64_t>(this));
    } else {
        JPH::Ref<JPH::CharacterSettings> charSettings =
                    new JPH::CharacterSettings;
        charSettings->mFriction = 1.f;
        charSettings->mShape = compoundShape.Get();
        charSettings->mMaxSlopeAngle = deg2rad(60.f);
        // charSettings->mAllowedDOFs |= JPH::EAllowedDOFs::RotationY;
        physChar = new JPH::Character(
                    charSettings, convert<JPH::Vec3>(rootPart->position()),
                    convert<JPH::Quat>(rootPart->cframe),
                    reinterpret_cast<uint64_t>(this), _world->system());
        physChar->AddToPhysicsSystem(JPH::EActivation::Activate);
        _world->AddCharacter(physChar);
    }

    this->rootPart = rootPart.get();
    this->rootShape = compoundShape.Get();
    this->internalJoints = internalJoints;
}

void PhysicsAssemblyImpl::mergeAssemblies(
            PhysicsWorldImpl* world,
            std::set<std::shared_ptr<PhysicsAssembly>> assemblies) {
    std::vector<std::shared_ptr<BasePart>> parts;
    std::set<std::shared_ptr<JointInstance>> internalJoints;
    for (auto& assembly : assemblies) {
        auto assemblyImpl =
                    std::dynamic_pointer_cast<PhysicsAssemblyImpl>(assembly);
        auto members = assemblyImpl->members;
        for (auto& member : members) {
            parts.push_back(member->shared<BasePart>());
        }
        internalJoints.insert(assemblyImpl->internalJoints.begin(),
                              assemblyImpl->internalJoints.end());
    }

    rebuildFromParts(world, parts, util::set_to_vec(internalJoints));
}

void PhysicsAssemblyImpl::mergeOrBuildPartWithNeighbors(
            PhysicsWorldImpl* world, std::shared_ptr<BasePart> part) {
    std::vector<std::shared_ptr<BasePart>> parts;
    std::set<std::shared_ptr<JointInstance>> internalJoints;
    auto assemblies = part->GetAdjacentAssemblies();
    for (auto& assembly : assemblies) {
        auto assemblyImpl =
                    std::dynamic_pointer_cast<PhysicsAssemblyImpl>(assembly);
        auto members = assemblyImpl->members;
        for (auto& member : members) {
            parts.push_back(member->shared<BasePart>());
        }
        internalJoints.insert(assemblyImpl->internalJoints.begin(),
                              assemblyImpl->internalJoints.end());
    }

    if (std::find(parts.begin(), parts.end(), part) == parts.end()) {
        parts.push_back(part);
    }

    rebuildFromParts(world, parts, util::set_to_vec(internalJoints));
}

void PhysicsAssemblyImpl::rebuild() {
    std::vector<std::shared_ptr<BasePart>> parts;
    for (auto& member : members) {
        parts.push_back(member->shared<BasePart>());
    }

    rebuildFromParts(_world, parts, internalJoints);
}

void PhysicsAssemblyImpl::rebuildFromParts(
            PhysicsWorldImpl* world,
            std::vector<std::shared_ptr<BasePart>> parts,
            std::vector<std::shared_ptr<JointInstance>> formerInternalJoints) {
    std::set<std::shared_ptr<JointInstance>> newlyActiveJoints;

    // While parts is not empty, take the first part, find all connected parts,
    // then build a new assembly using it
    while (!parts.empty()) {
        auto part = *parts.begin();

        // Part is removed from workspace, unset the assembly
        if (part->workspace() == nullptr) {
            setAssembly(part, nullptr);
            parts.erase(parts.begin());
            continue;
        }

        std::shared_ptr<BasePart> rootPart;
        std::vector<std::shared_ptr<BasePart>> members;
        std::vector<std::shared_ptr<JointInstance>> internalJoints;
        std::vector<std::shared_ptr<JointInstance>> externalJoints;
        part->GetConnectedPartsForAssembly(members, rootPart, internalJoints,
                                           externalJoints);
        for (auto& member : members) {
            eraseIfFound(parts, member);
        }

        newlyActiveJoints.insert(internalJoints.begin(), internalJoints.end());

        auto assembly = std::make_shared<PhysicsAssemblyImpl>(world);
        assembly->build(members, rootPart, internalJoints);

        // Update external joints
        for (auto& joint : externalJoints) {
            // TODO:
            // joint->notifyAssemblyChanged();
        }
    }

    std::vector<std::shared_ptr<JointInstance>> inactiveJoints;
    std::set_difference(formerInternalJoints.begin(),
                        formerInternalJoints.end(), newlyActiveJoints.begin(),
                        newlyActiveJoints.end(),
                        std::back_inserter(inactiveJoints));

    for (auto& joint : newlyActiveJoints) {
        joint->setActive(true);
    }

    for (auto& joint : inactiveJoints) {
        joint->setActive(false);
    }
}

void PhysicsAssemblyImpl::syncPartProperties() {
    JPH::BodyInterface& intf = _world->system()->GetBodyInterface();

    JPH::Vec3 jPos;
    JPH::Quat jRot;
    if (physChar) {
        physChar->GetPositionAndRotation(jPos, jRot);
    } else {
        intf.GetPositionAndRotation(bodyId, jPos, jRot);
    }
    CFrame bodyFrame = CFrame(convert<Vector3>(jPos), convert<glm::quat>(jRot));
    Vector3 rotVelocity = convert<Vector3>(intf.GetAngularVelocity(
                bodyId)); // TODO: (tgr) double check that this
                          // uses the right units (ie deg/rad)

    for (auto& [part, localFrame] : offsets) {
        // TODO: (tgr) fire update signals
        CFrame partFrame = bodyFrame * localFrame;
        part->cframe = partFrame;
        part->rotVelocity = rotVelocity;
        part->velocity = convert<Vector3>(intf.GetPointVelocity(
                    bodyId, convert<JPH::Vec3>(partFrame.Position())));
    }
}

std::shared_ptr<BasePart>
PhysicsAssemblyImpl::partFromSubShapeID(JPH::SubShapeID id) {
    uint64_t userData = rootShape->GetSubShapeUserData(id);
    return reinterpret_cast<BasePart*>(userData)->shared<BasePart>();
}

const JPH::Shape* PhysicsAssemblyImpl::shapeFromSubShapeID(JPH::SubShapeID id) {
    JPH::SubShapeID remainder;
    return rootShape->GetLeafShape(id, remainder);
}

// TODO: This is inaccurate, because it doesn't read the characters position and rotation.
// This is because it's broken for some reason within the character controller. Figure out
// why and get rid of moveBy
CFrame PhysicsAssemblyImpl::cframe() {
    JPH::BodyInterface& intf = _world->system()->GetBodyInterface();

    JPH::Vec3 pos;
    JPH::Quat rot;
    intf.GetPositionAndRotation(bodyId, pos, rot);

    return convert<CFrame>(rot) + convert<Vector3>(pos);
}

static const JPH::EAllowedDOFs lockedDof =
            JPH::EAllowedDOFs::TranslationX | JPH::EAllowedDOFs::TranslationY |
            JPH::EAllowedDOFs::TranslationZ | JPH::EAllowedDOFs::RotationY;

void PhysicsAssemblyImpl::setKeepUpright(bool upright) {
    JPH::BodyLockWrite lock(_world->system()->GetBodyLockInterface(), bodyId);

    auto& body = lock.GetBody();
    body.GetMotionProperties()->SetMassProperties(
                upright ? lockedDof : JPH::EAllowedDOFs::All,
                body.GetShape()->GetMassProperties());
}

bool PhysicsAssemblyImpl::keepUpright() {
    JPH::BodyLockRead lock(_world->system()->GetBodyLockInterface(), bodyId);

    return lock.GetBody().GetMotionProperties()->GetAllowedDOFs() == lockedDof;
}

std::vector<std::shared_ptr<JointInstance>>
PhysicsAssemblyImpl::getInternalJoints() {
    return internalJoints;
}

void PhysicsAssemblyImpl::move(CFrame newFrame) {
    if (physChar == nullptr) {
        JPH::BodyInterface& intf = _world->system()->GetBodyInterface();

        intf.SetPositionAndRotation(
                    bodyId, convert<JPH::Vec3>(newFrame.Position()),
                    convert<JPH::Quat>(newFrame), JPH::EActivation::Activate);
    } else {
        physChar->SetPositionAndRotation(
                    convert<JPH::Vec3>(newFrame.Position()),
                    convert<JPH::Quat>(newFrame), JPH::EActivation::Activate);
    }

    syncPartProperties();
}

void PhysicsAssemblyImpl::moveBy(Vector3 offset) {
    JPH::Vec3 pos;

    if (physChar == nullptr) {
        JPH::BodyInterface& intf = _world->system()->GetBodyInterface();
        pos = intf.GetPosition(bodyId);
    } else {
        pos = physChar->GetPosition();
    }

    if (physChar == nullptr) {
        JPH::BodyInterface& intf = _world->system()->GetBodyInterface();

        Logger::debug("cur: {}, sum: {}", convert<Vector3>(pos).ToString(), (convert<Vector3>(pos) + offset).ToString());
        intf.SetPosition(bodyId, pos + convert<JPH::Vec3>(offset),
                         JPH::EActivation::Activate);
    } else {
        physChar->SetPosition(pos + convert<JPH::Vec3>(offset),
                              JPH::EActivation::Activate);
    }

    syncPartProperties();
}

Vector3 PhysicsAssemblyImpl::characterGroundVelocity() {
    if (!physChar) return {};
    return convert<Vector3>(physChar->GetGroundVelocity());
}

bool PhysicsAssemblyImpl::characterOnGround() {
    if (!physChar) return false;
    // Steep ground is triggered occasionally by hugging a wall
    return physChar->GetGroundState() == JPH::Character::EGroundState::OnGround;
}

Vector3 PhysicsAssemblyImpl::characterVelocity() {
    if (!physChar) return {};
    return convert<Vector3>(physChar->GetLinearVelocity());
}

void PhysicsAssemblyImpl::setCharacterVelocity(Vector3 impulse) {
    if (!physChar) return;
    physChar->SetLinearVelocity(convert<JPH::Vec3>(impulse));
}

CFrame PhysicsAssemblyImpl::characterRotation() {
    if (!physChar) return {};
    return convert<CFrame>(physChar->GetRotation());
}

void PhysicsAssemblyImpl::setCharacterRotation(CFrame cframe) {
    if (!physChar) return;
    physChar->SetRotation(convert<JPH::Quat>(cframe));
}

void PhysicsAssemblyImpl::setVelocityFromPart(std::shared_ptr<BasePart> part,
                                              Vector3 velocity) {
    // TODO:
}

void PhysicsAssemblyImpl::setRotVelocityFromPart(std::shared_ptr<BasePart> part,
                                                 Vector3 velocity) {
    // TODO:
}