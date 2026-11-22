#pragma once

#include "jointinstance.h"

// This is an invisible class, it does not have reflection metadata nor does it
// appear in the inheritence hierarchy
class RigidJoint : public JointInstance {
protected:
    void onBecomeValid() override;
    void onBecomeInvalid() override;
};