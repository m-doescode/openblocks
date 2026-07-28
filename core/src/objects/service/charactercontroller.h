#pragma once

#include <memory>

#include "objectmodel/macro.h"
#include "objects/base/service.h"
#include "objects/humanoid.h"
#include "physics/assembly.h"

class CharacterController : public Service {
    INSTANCE_HEADER
public:
    enum class Action { FORWARD, BACKWARDS, RIGHT, LEFT, JUMP };

    float zMotion = 0.f;
    float xMotion = 0.f;
    bool jumping = false;

protected:
    std::weak_ptr<Instance> _character;

    void InitService() override;
    bool initialized = false;

    void GameTick() override;

    nullable std::shared_ptr<physics::PhysicsAssembly> characterAssembly();
    nullable std::shared_ptr<Humanoid> humanoid();

public:
    void setCharacter(std::shared_ptr<Instance>);
    inline std::shared_ptr<Instance> character() {
        return _character.expired() ? nullptr : _character.lock();
    }

    static inline std::shared_ptr<Instance> Create() {
        return new_instance<CharacterController>();
    };

    void InputAction(Action action, bool down);

    void MakeCharacter();
};