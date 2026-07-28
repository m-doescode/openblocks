#include <algorithm>
#include <iterator>
#include <memory>
#include <set>
#include <vector>

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyType.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/RayCast.h>

#include "Jolt/Physics/Character/Character.h"
#include "logger.h"
#include "objects/part/basepart.h"
#include "physics.h"
#include "physics/impl/jolt/assembly.h"
#include "physics/impl/jolt/convert.h"
#include "world.h"

using namespace physics;
using namespace physics::jolt;

constexpr int maxBodies = 4096;
constexpr int maxBodyPairs = 4096;
constexpr int maxContactContraints = 4096;

PhysicsWorldImpl::PhysicsWorldImpl() {
    _system = new JPH::PhysicsSystem();
    _system->Init(maxBodies, 0, maxBodyPairs, maxContactContraints, broadLayers,
                  objectBroadFilter, objectLayerFilter);
    _system->SetGravity(JPH::Vec3(0, -196, 0));

    // JPH::PhysicsSettings settings = system->GetPhysicsSettings();
    // system->SetPhysicsSettings(settings);
}

PhysicsWorldImpl::~PhysicsWorldImpl() { delete _system; }

void PhysicsWorldImpl::Step(float deltaTime) {
    // Depending on the load, it may be necessary to call this with a differing
    // collision step count 5 seems to be a good number supporting the high
    // gravity
    _system->Update(deltaTime, 5, allocator, jobSystem);

    JPH::BodyInterface& bodyIntf = _system->GetBodyInterface();

    // Only update active parts
    JPH::BodyIDVector bodies;
    _system->GetActiveBodies(JPH::EBodyType::RigidBody, bodies);
    for (JPH::BodyID bodyId : bodies) {
        PhysicsAssemblyImpl& body = *reinterpret_cast<PhysicsAssemblyImpl*>(
            bodyIntf.GetUserData(bodyId));

        body.syncPartProperties();
    }
    
    // Post-simulate characters
    for (JPH::Character* character : activeCharacters) {
        character->PostSimulation(0.01f);
    }
}

// void PhysicsWorldImpl::MarkAssemblyDirty(std::shared_ptr<BasePart> part) {
//     // part.GetConnectedParts();
// }

// void PhysicsWorldImpl::BuildAssembly(std::shared_ptr<BasePart> part) {
//     auto parts = part->GetConnectedParts();
//     auto assembly = std::make_shared<PhysicsAssemblyImpl>(this);
//     assembly->build(parts);
// }

// void PhysicsWorldImpl::RebuildAssemblies(
//     std::set<PhysicsAssembly*> assembliesIn) {
//     std::set<PhysicsAssemblyImpl*> assemblies;
//     std::transform(assembliesIn.begin(), assembliesIn.end(),
//                    std::inserter(assemblies, assemblies.begin()), [](auto&
//                    it) {
//                        return dynamic_cast<PhysicsAssemblyImpl*>(it);
//                    });
//     PhysicsAssemblyImpl::rebuildAssemblies(this, assemblies);
// }

void PhysicsWorldImpl::SplitAssembly(
    std::shared_ptr<PhysicsAssembly> assembly) {
    assembly->rebuild();
}

void PhysicsWorldImpl::MergeAssemblies(
    std::set<std::shared_ptr<PhysicsAssembly>> assemblies) {
    PhysicsAssemblyImpl::mergeAssemblies(this, assemblies);
}

void PhysicsWorldImpl::MergeOrBuildPartWithNeighbors(
    std::shared_ptr<BasePart> part) {
    PhysicsAssemblyImpl::mergeOrBuildPartWithNeighbors(this, part);
}

void PhysicsWorldImpl::RemovePartFromAssembly(std::shared_ptr<BasePart> part) {
    return part->physicsAssembly()->rebuild();
}

namespace {
class RayCastBodyFilter : public JPH::BodyFilter {
    bool ShouldCollideLocked(const JPH::Body& inBody) const override {
        PhysicsAssemblyImpl& assembly =
            *reinterpret_cast<PhysicsAssemblyImpl*>(inBody.GetUserData());

        // Ignore specifically "hidden" parts from raycast
        // TODO: Replace this with a better system... Please.
        if (assembly.ignoredFromRaycast) return false;

        return true;
    }
};
}; // namespace

std::optional<const RaycastResult>
PhysicsWorldImpl::CastRayNearest(Vector3 point, Vector3 rotation,
                                 float maxLength) {
    const JPH::BodyLockInterface& lockInterface =
        _system->GetBodyLockInterfaceNoLock();
    const JPH::BodyInterface& interface = _system->GetBodyInterface();
    const JPH::NarrowPhaseQuery& query = _system->GetNarrowPhaseQuery();

    // First we cast a ray to find a matching part
    Vector3 end = point + rotation.Unit() * maxLength;
    JPH::RRayCast ray{convert<JPH::Vec3>(point), convert<JPH::Vec3>(end)};
    JPH::RayCastResult result;
    RayCastBodyFilter bodyFilter;
    bool hitFound = query.CastRay(ray, result, {}, {}, bodyFilter);

    // No matches found, return empty
    if (!hitFound) return std::nullopt;

    // Next we cast a ray to find the hit surface and its world position and
    // normal
    JPH::BodyID hitBodyId = result.mBodyID;
    PhysicsAssemblyImpl& assembly = *reinterpret_cast<PhysicsAssemblyImpl*>(
        interface.GetUserData(hitBodyId));
    const JPH::Shape* rootShape = interface.GetShape(hitBodyId);
    const JPH::Shape* shape = assembly.shapeFromSubShapeID(result.mSubShapeID2);
    std::shared_ptr<BasePart> part =
        assembly.partFromSubShapeID(result.mSubShapeID2);

    // Find the hit position and hence the surface normal of the shape at that
    // specific point
    Vector3 hitPosition =
        point + rotation.Unit() * (maxLength * result.mFraction);
    JPH::Vec3 surfaceNormal = rootShape->GetSurfaceNormal(
        result.mSubShapeID2,
        convert<JPH::Vec3>(part->cframe.Inverse() * hitPosition));
    Vector3 worldNormal =
        part->cframe.Rotation() * convert<Vector3>(surfaceNormal);

    return RaycastResult{
        .worldPoint = hitPosition,
        .worldNormal = worldNormal,
        .hitPart = part,
    };
}

void PhysicsWorldImpl::AddCharacter(JPH::Character* character) {
    activeCharacters.push_back(character);
}

void PhysicsWorldImpl::RemoveCharacter(JPH::Character* character) {
    activeCharacters.erase(
        std::find(activeCharacters.begin(), activeCharacters.end(), character));
}