#pragma once

#include <map>
#include <memory>

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Collision/Shape/CompoundShape.h>
#include <Jolt/Physics/Collision/Shape/SubShapeID.h>

#include "objects/part/basepart.h"
#include "physics/assembly.h"
#include "physics/impl/jolt/world.h"

namespace physics::jolt {
class PhysicsAssemblyImpl : public PhysicsAssembly {
    PhysicsWorldImpl* world;

    JPH::Shape* rootShape;
    JPH::BodyID bodyId;
    std::map<BasePart*, CFrame> offsets;
    std::map<uint32_t, BasePart*> partByShape; // from userdata field
    BasePart* rootPart;
    uint32_t lastShapeId = 0;

public:
    PhysicsAssemblyImpl(PhysicsWorldImpl* world);
    ~PhysicsAssemblyImpl() override;

    /** Syncs the Jolt body's properties to its constituent parts */
    void syncPartProperties();
    void build(std::vector<std::shared_ptr<BasePart>> parts);
    std::shared_ptr<BasePart> partFromSubShapeID(JPH::SubShapeID);
    const JPH::Shape* shapeFromSubShapeID(JPH::SubShapeID);
};
} // namespace physics::jolt