#pragma once

#include <memory>

#include "objectmodel/macro.h"
#include "objects/base/instance.h"
#include "types/cframe.h"
#include "utils.h"

class BasePart;
class Workspace;

class JointInstance : public Instance {
    INSTANCE_HEADER

    std::weak_ptr<BasePart> oldPart0;
    std::weak_ptr<BasePart> oldPart1;

protected:
    // The workspace the joint was created in, if it exists
    std::weak_ptr<Workspace> jointWorkspace;

    nullable std::shared_ptr<Workspace> jointWorkspace2();

    bool lastValid = false;
    bool _active = false;

    void OnAncestryChanged(nullable std::shared_ptr<Instance>,
                           nullable std::shared_ptr<Instance>) override;

    nullable std::shared_ptr<Workspace>
                workspaceOfPart(std::shared_ptr<BasePart>);
    inline void onUpdated(std::string property, Value prev, Value next) {
        Update(property, prev, next);
    };

    virtual void buildJoint() = 0;
    virtual bool isDrivenJoint();

    virtual void OnBecomeValid();
    virtual void OnBecomeInvalid();

public:
    void Update(std::string = "", Value = {}, Value = {});
    virtual void OnPartParamsUpdated();

    nullable std::shared_ptr<BasePart> other(notnull std::shared_ptr<BasePart>);
    bool isValid();
    inline virtual bool isRigid() { return false; }

    // TODO: (tgr) Make these private
    std::weak_ptr<BasePart> _part0;
    std::weak_ptr<BasePart> _part1;
    CFrame _c0;
    CFrame _c1;

    inline std::shared_ptr<BasePart> part0() { return _part0.lock(); }
    inline std::shared_ptr<BasePart> part1() { return _part1.lock(); }
    inline CFrame c0() { return _c0; }
    inline CFrame c1() { return _c1; }

    virtual void setPart0(std::shared_ptr<BasePart>);
    virtual void setPart1(std::shared_ptr<BasePart>);
    virtual void setC0(CFrame);
    virtual void setC1(CFrame);

    inline bool active() { return _active; }
    void setActive(bool value);

    virtual void OnPhysicsStep(float deltaTime);

    JointInstance();
    ~JointInstance();
};

#undef DEF_PROP_PHYS