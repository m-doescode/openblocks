#pragma once

#include <map>
#include <memory>

#include "objectmodel/macro.h"
#include "objects/base/instance.h"
#include "types/cframe.h"
#include "util/nullable.h"

class BasePart;
class Workspace;

class JointInstance : public Instance {
    INSTANCE_HEADER

    bool _wasValid = false;

protected:
    void OnAncestryChanged(nullable std::shared_ptr<Instance>,
                           nullable std::shared_ptr<Instance>) override;

    virtual void onBecomeValid() = 0;
    virtual void onBecomeInvalid() = 0;

    CFrame _c0;
    CFrame _c1;
    std::weak_ptr<BasePart> _part0;
    std::weak_ptr<BasePart> _part1;

public:
    using JointMapType = std::multimap<std::weak_ptr<BasePart>, std::weak_ptr<JointInstance>, std::owner_less<std::weak_ptr<BasePart>>>;
    static JointMapType jointMap;

    std::shared_ptr<BasePart> otherPart(std::shared_ptr<BasePart>);
    // Triggered whenever the validity of the joint might change
    void Update();
    
    bool isValid();

    inline std::shared_ptr<BasePart> part0() { return _part0.lock(); }
    inline std::shared_ptr<BasePart> part1() { return _part1.lock(); }
    inline CFrame c0() { return _c0; }
    inline CFrame c1() { return _c1; }

    virtual void setPart0(std::shared_ptr<BasePart>);
    virtual void setPart1(std::shared_ptr<BasePart>);
    virtual void setC0(CFrame);
    virtual void setC1(CFrame);

    inline virtual void OnPartParamsUpdated() {}

    JointInstance();
    ~JointInstance();
};