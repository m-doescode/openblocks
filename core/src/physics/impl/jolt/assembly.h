#pragma once

#include <map>
#include <memory>
#include <set>
#include <vector>

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Character/Character.h>
#include <Jolt/Physics/Collision/Shape/CompoundShape.h>
#include <Jolt/Physics/Collision/Shape/SubShapeID.h>

#include "objects/part/basepart.h"
#include "physics/assembly.h"
#include "physics/impl/jolt/world.h"

namespace physics::jolt {
class PhysicsAssemblyImpl : public PhysicsAssembly {
    PhysicsWorldImpl* _world;
    std::weak_ptr<PhysicsWorldImpl> _world_weak;

    JPH::Shape* rootShape;
    JPH::BodyID bodyId;
    std::map<BasePart*, CFrame> offsets;
    BasePart* rootPart;
    std::vector<BasePart*> members;
    JPH::Character* physChar;
    std::vector<std::shared_ptr<JointInstance>> internalJoints;

public:
    PhysicsAssemblyImpl(PhysicsWorldImpl* world);
    ~PhysicsAssemblyImpl() override;

    // static void rebuildAssemblies(PhysicsWorldImpl* world,
    // std::set<PhysicsAssemblyImpl*> assemblies);
    static void rebuildFromParts(PhysicsWorldImpl* world,
                                 std::vector<std::shared_ptr<BasePart>> parts,
                                 std::vector<std::shared_ptr<JointInstance>>
                                             formerInternalJoints);

    static void mergeAssemblies(PhysicsWorldImpl* world,
                                std::set<std::shared_ptr<PhysicsAssembly>>);
    static void mergeOrBuildPartWithNeighbors(PhysicsWorldImpl* world,
                                              std::shared_ptr<BasePart>);
    void rebuild() override;

    inline physics::PhysicsWorld& world() override { return *_world; }

    /** Syncs the Jolt body's properties to its constituent parts */
    void syncPartProperties();
    void build(std::vector<std::shared_ptr<BasePart>> parts,
               std::shared_ptr<BasePart> rootPart,
               std::vector<std::shared_ptr<JointInstance>> internalJoints);
    std::shared_ptr<BasePart> partFromSubShapeID(JPH::SubShapeID);
    const JPH::Shape* shapeFromSubShapeID(JPH::SubShapeID);

    CFrame cframe() override;

    void setKeepUpright(bool) override;
    bool keepUpright() override;

    std::vector<std::shared_ptr<JointInstance>> getInternalJoints() override;
    void move(CFrame newFrame) override;

    // physChar's cframe is different from the body one for some reason, breaking
    // all the charactercontroller code. I don't want to fix that right now so this is
    // a hotfix
    void moveBy(Vector3 offset) override;

    Vector3 characterGroundVelocity() override;
    bool characterOnGround() override;
    Vector3 characterVelocity() override;
    void setCharacterVelocity(Vector3) override;
    CFrame characterRotation() override;
    void setCharacterRotation(CFrame) override;

    void setVelocityFromPart(std::shared_ptr<BasePart> part,
                             Vector3 velocity) override;
    void setRotVelocityFromPart(std::shared_ptr<BasePart> part,
                                Vector3 velocity) override;
};
} // namespace physics::jolt