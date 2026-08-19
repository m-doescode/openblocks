#include <memory>
#include <mutex>
#include <set>

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyType.h>
#include <Jolt/Physics/Character/Character.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/CollisionCollectorImpl.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/Shape/SubShapeIDPair.h>

#include "objects/part/basepart.h"
#include "physics.h"
#include "physics/impl/jolt/assembly.h"
#include "physics/impl/jolt/convert.h"
#include "physics/world.h"
#include "world.h"

using namespace physics;
using namespace physics::jolt;

constexpr int maxBodies = 4096;
constexpr int maxBodyPairs = 4096;
constexpr int maxContactContraints = 4096;

void PhysicsWorldImpl::ContactListener::OnContactAdded(
            const JPH::Body& inBody1, const JPH::Body& inBody2,
            const JPH::ContactManifold& inManifold,
            JPH::ContactSettings& ioSettings) {

    std::shared_ptr<BasePart> part1 =
                reinterpret_cast<BasePart*>(
                            inBody1.GetShape()->GetSubShapeUserData(
                                        inManifold.mSubShapeID1))
                            ->shared<BasePart>();

    std::shared_ptr<BasePart> part2 =
                reinterpret_cast<BasePart*>(
                            inBody2.GetShape()->GetSubShapeUserData(
                                        inManifold.mSubShapeID2))
                            ->shared<BasePart>();

    {
        std::scoped_lock lock(world->contactEventQueueMutex);
        world->contactEventQueue.push(
                    { ContactEvent::Type::ADDED, part1, part2 });
    }

    JPH::SubShapeIDPair idPair{ inBody1.GetID(), inManifold.mSubShapeID1,
                                inBody2.GetID(), inManifold.mSubShapeID2 };
    activeContacts[idPair] = { part1, part2 };
}

void PhysicsWorldImpl::ContactListener::OnContactRemoved(
            const JPH::SubShapeIDPair& inSubShapePair) {
    if (activeContacts.contains(inSubShapePair)) {
        auto& pair = activeContacts[inSubShapePair];

        auto part1 = pair.first.lock();
        auto part2 = pair.second.lock();

        {
            std::scoped_lock lock(world->contactEventQueueMutex);
            world->contactEventQueue.push(
                        { ContactEvent::Type::REMOVED, part1, part2 });
        }

        activeContacts.erase(inSubShapePair);
    }
}

PhysicsWorldImpl::PhysicsWorldImpl() {
    _system = new JPH::PhysicsSystem();
    _system->Init(maxBodies, 0, maxBodyPairs, maxContactContraints, broadLayers,
                  objectBroadFilter, objectLayerFilter);
    _system->SetGravity(JPH::Vec3(0, -196, 0));
    _system->SetContactListener(&contactListener);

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

    // Fire contact events
    {
        std::scoped_lock lock(contactEventQueueMutex);
        while (!contactEventQueue.empty()) {
            auto event = contactEventQueue.front();
            contactEventQueue.pop();

            auto part1 = event.part1.lock();
            auto part2 = event.part2.lock();

            if (event.type == ContactEvent::Type::ADDED) {
                if (part1 != nullptr)
                    part1->Touched->Fire({ Value::from(part2) });
                if (part2 != nullptr)
                    part2->Touched->Fire({ Value::from(part1) });
            } else if (event.type == ContactEvent::Type::REMOVED) {
                if (part1 != nullptr)
                    part1->TouchEnded->Fire({ Value::from(part2) });
                if (part2 != nullptr)
                    part2->TouchEnded->Fire({ Value::from(part1) });
            }
        }
    }
}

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
class RayCastShapeFilter : public JPH::ShapeFilter {
    RaycastPartFilter filter;

    bool
    ShouldCollide(const JPH::Shape* inShape2,
                  const JPH::SubShapeID& inSubShapeIDOfShape2) const override {
        // Ignore parent shapes
        if (inShape2->GetUserData() == 0) return true;
        BasePart* part = reinterpret_cast<BasePart*>(inShape2->GetUserData());
        return !part->excludedFromRayCasts &&
               (!filter || filter(part->shared<BasePart>()));
    }

public:
    RayCastShapeFilter(RaycastPartFilter filter = nullptr) : filter(filter) {}
};
}; // namespace

std::optional<const RaycastResult>
PhysicsWorldImpl::CastRayNearest(Vector3 point, Vector3 rotation,
                                 float maxLength, RaycastPartFilter filter) {
    const JPH::BodyLockInterface& lockIntf = _system->GetBodyLockInterface();
    const JPH::NarrowPhaseQuery& query = _system->GetNarrowPhaseQuery();

    // First we cast a ray to find a matching part
    Vector3 end = point + rotation.Unit() * maxLength;
    JPH::RRayCast ray{ convert<JPH::Vec3>(point), convert<JPH::Vec3>(end) };
    JPH::ClosestHitCollisionCollector<JPH::CastRayCollector> collector;
    JPH::RayCastSettings settings;
    query.CastRay(ray, settings, collector, {}, {}, {},
                  RayCastShapeFilter(filter));

    // No matches found, return empty
    if (!collector.HadHit()) return std::nullopt;

    JPH::BodyLockRead lock(lockIntf, collector.mHit.mBodyID);
    const JPH::Body& body = lock.GetBody();

    // Next we cast a ray to find the hit surface and its world position and
    // normal
    PhysicsAssemblyImpl& assembly =
                *reinterpret_cast<PhysicsAssemblyImpl*>(body.GetUserData());
    const JPH::Shape* rootShape = body.GetShape();
    std::shared_ptr<BasePart> part =
                assembly.partFromSubShapeID(collector.mHit.mSubShapeID2);

    // Find the hit position and hence the surface normal of the shape at
    // that specific point
    Vector3 hitPosition = point + rotation.Unit() * (maxLength *
                                                     collector.mHit.mFraction);
    JPH::Vec3 surfaceNormal = rootShape->GetSurfaceNormal(
                collector.mHit.mSubShapeID2,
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
    activeCharacters.erase(std::find(activeCharacters.begin(),
                                     activeCharacters.end(), character));
}