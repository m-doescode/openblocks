#pragma once

#include <memory>
#include <vector>

#include "types/cframe.h"
#include "types/vector.h"
#include "util/linktree.h"
#include "util/tree.h"

class BasePart;
class JointInstance;
class RigidJoint;

namespace physics {
class PhysicsWorld;

class PhysicsAssembly : public std::enable_shared_from_this<PhysicsAssembly> {
public:
    using MemberTree =
        util::linktree<std::weak_ptr<BasePart>, std::weak_ptr<RigidJoint>>;

protected:
    static void setAssembly(std::shared_ptr<BasePart>,
                            std::shared_ptr<physics::PhysicsAssembly>);

    MemberTree members;

    PhysicsAssembly(MemberTree members);

public:
    virtual ~PhysicsAssembly() = default;

    virtual physics::PhysicsWorld& world() = 0;

    virtual void rebuild() = 0;

    // Constraints
    virtual CFrame cframe() = 0;

    virtual void setKeepUpright(bool) = 0;
    virtual bool keepUpright() = 0;

    virtual std::vector<std::shared_ptr<JointInstance>> getInternalJoints() = 0;
    virtual void move(CFrame newFrame) = 0;
    virtual void moveBy(Vector3 offset) = 0;

    virtual Vector3 characterGroundVelocity() = 0;
    virtual bool characterOnGround() = 0;
    virtual Vector3 characterVelocity() = 0;
    virtual void setCharacterVelocity(Vector3) = 0;
    virtual CFrame characterRotation() = 0;
    virtual void setCharacterRotation(CFrame) = 0;

    virtual void setVelocityFromPart(std::shared_ptr<BasePart> part,
                                     Vector3 velocity) = 0;
    virtual void setRotVelocityFromPart(std::shared_ptr<BasePart> part,
                                        Vector3 velocity) = 0;
};
} // namespace physics