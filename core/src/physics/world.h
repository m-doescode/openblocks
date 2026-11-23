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

    virtual std::shared_ptr<PhysicsAssembly> createAssembly(PhysicsAssembly::MemberTree) = 0;
    std::shared_ptr<PhysicsAssembly>
    createAssembly(const std::shared_ptr<BasePart>& root);

    virtual void Step(float deltaTime) = 0;

    virtual std::optional<const RaycastResult>
    CastRayNearest(Vector3 point, Vector3 rotation, float maxLength,
                   RaycastPartFilter filter = nullptr) = 0;
};
} // namespace physics