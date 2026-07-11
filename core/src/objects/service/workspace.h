#pragma once

#include <memory>
#include <mutex>
#include <queue>

#include <glm/ext/vector_float3.hpp>

#include "objectmodel/macro.h"
#include "objects/base/service.h"
#include "objects/camera.h"
#include "physics/world.h"
#include "rendering/frustum.h"

class BasePart;
class Snap;
class Weld;
class Rotate;
class RotateV;

struct ContactItem {
    std::shared_ptr<BasePart> part0;
    std::shared_ptr<BasePart> part1;
    enum {
        CONTACTITEM_TOUCHED,
        CONTACTITEM_TOUCHENDED,
    } action;
};

class Workspace : public Service {
    INSTANCE_HEADER

    std::queue<ContactItem> contactQueue;
    std::mutex contactQueueLock;

    std::shared_ptr<physics::PhysicsWorld> _physicsWorld;

protected:
    bool initialized = false;

public:
    Workspace();
    ~Workspace();

    void InitService() override;
    void OnRun() override;

    std::recursive_mutex queueLock;

    float fallenPartsDestroyHeight = -500;
    std::weak_ptr<Camera> currentCamera;

    std::shared_ptr<Camera> GetCamera();

    inline std::shared_ptr<physics::PhysicsWorld> physicsWorld() { return _physicsWorld; };

    // static inline std::shared_ptr<Workspace> New() { return
    // new_instance<Workspace>(); };
    static inline std::shared_ptr<Instance> Create() {
        return new_instance<Workspace>();
    };

    void PhysicsStep(float deltaTime);
    // TODO: (tgr) Physics refactor
    // inline std::optional<const RaycastResult>
    // CastRayNearest(glm::vec3 point, glm::vec3 rotation, float maxLength,
    //                std::optional<RaycastFilter> filter = std::nullopt,
    //                unsigned short categoryMaskBits = 0xFFFF) {
    //     return physicsWorld->castRay(point, rotation, maxLength, filter,
    //                                  categoryMaskBits);
    // }
    std::vector<std::shared_ptr<Instance>> CastFrustum(Frustum frustum);
};