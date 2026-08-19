#pragma once

#include <map>
#include <memory>
#include <mutex>
#include <queue>
#include <utility>
#include <vector>

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/ContactListener.h>
#include <Jolt/Physics/PhysicsSystem.h>

#include "physics/impl/jolt/filter.h"
#include "physics/world.h"

namespace JPH {
class Character;
}

namespace physics::jolt {
struct ContactEvent {
    enum class Type {
        ADDED,
        REMOVED
    } type;
    std::weak_ptr<BasePart> part1;
    std::weak_ptr<BasePart> part2;
};

class PhysicsWorldImpl : public PhysicsWorld {
    class ContactListener : public JPH::ContactListener {
        PhysicsWorldImpl* world;
        std::map<JPH::SubShapeIDPair,
                 std::pair<std::weak_ptr<BasePart>, std::weak_ptr<BasePart>>>
                    activeContacts;

    public:
        ContactListener(PhysicsWorldImpl* world) : world(world) {}

        void OnContactAdded(const JPH::Body& inBody1, const JPH::Body& inBody2,
                            const JPH::ContactManifold& inManifold,
                            JPH::ContactSettings& ioSettings) override;

        void
        OnContactRemoved(const JPH::SubShapeIDPair& inSubShapePair) override;
    };

    JPH::PhysicsSystem* _system;
    std::vector<JPH::Character*> activeCharacters;

    // Filters
    BroadPhaseLayerInterface broadLayers;
    ObjectLayerPairFilter objectLayerFilter;
    ObjectBroadPhaseFilter objectBroadFilter;
    SimShapeFilter simShapeFilter;

    ContactListener contactListener{ this };
    std::queue<ContactEvent> contactEventQueue;
    std::mutex contactEventQueueMutex;

public:
    PhysicsWorldImpl();
    ~PhysicsWorldImpl() override;

    inline auto system() { return _system; }

    void Step(float deltaTime) override;

    void SplitAssembly(std::shared_ptr<PhysicsAssembly>) override;
    void MergeAssemblies(std::set<std::shared_ptr<PhysicsAssembly>>) override;
    void MergeOrBuildPartWithNeighbors(std::shared_ptr<BasePart>) override;
    void RemovePartFromAssembly(std::shared_ptr<BasePart>) override;

    std::optional<const RaycastResult>
    CastRayNearest(Vector3 point, Vector3 rotation, float maxLength,
                   RaycastPartFilter filter = nullptr) override;

    void AddCharacter(JPH::Character*);
    void RemoveCharacter(JPH::Character*);
};
} // namespace physics::jolt