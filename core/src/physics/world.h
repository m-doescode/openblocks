#pragma once

#include <memory>
#include <set>

#include "physics/assembly.h"
#include "types/vector.h"
#include "util/nullable.h"

class BasePart;

namespace physics {

struct RaycastResult {
    Vector3 worldPoint;
    Vector3 worldNormal;
    nullable std::shared_ptr<BasePart> hitPart;
};

using RaycastPartFilter = std::function<bool(std::shared_ptr<BasePart>)>;

class PhysicsWorld : public std::enable_shared_from_this<PhysicsWorld> {
public:
    virtual ~PhysicsWorld() = default;

    static std::shared_ptr<PhysicsWorld> create();

    virtual void Step(float deltaTime) = 0;

    /* Splits an assembly into others */
    virtual void SplitAssembly(std::shared_ptr<PhysicsAssembly>) = 0;

    /* Merges different assemblies into one */
    virtual void
                MergeAssemblies(std::set<std::shared_ptr<PhysicsAssembly>>) = 0;

    /* Merges a part with all of its connected neighbors*/
    virtual void MergeOrBuildPartWithNeighbors(std::shared_ptr<BasePart>) = 0;

    /* Removes a part from its assembly, splitting it if necessary */
    virtual void RemovePartFromAssembly(std::shared_ptr<BasePart>) = 0;

    virtual std::optional<const RaycastResult>
    CastRayNearest(Vector3 point, Vector3 rotation, float maxLength,
                   RaycastPartFilter filter = nullptr) = 0;
};
} // namespace physics