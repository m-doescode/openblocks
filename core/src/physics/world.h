#pragma once

#include <memory>

#include "types/vector.h"
#include "utils.h"

class BasePart;

namespace physics {

struct RaycastResult {
    Vector3 worldPoint;
    Vector3 worldNormal;
    nullable std::shared_ptr<BasePart> hitPart;
};

class PhysicsWorld : public std::enable_shared_from_this<PhysicsWorld> {
public:
    virtual ~PhysicsWorld() = default;

    static std::shared_ptr<PhysicsWorld> create();

    virtual void Step(float deltaTime) = 0;

    // /** Marks an assembly as dirty, it will be rebuilt next tick */
    // virtual void MarkAssemblyDirty(std::shared_ptr<BasePart>) = 0;

    /** Joins a part to an existing assembly, or creates a new one for it */
    virtual void JoinToAssembly(std::shared_ptr<BasePart>) = 0;

    virtual std::optional<const RaycastResult>
    CastRayNearest(Vector3 point, Vector3 rotation, float maxLength) = 0;
};
} // namespace physics