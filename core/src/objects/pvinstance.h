#pragma once

#include "objectmodel/macro.h"
#include "objects/base/instance.h"

class PVInstance : public Instance {
    INSTANCE_HEADER

protected:
    PVInstance();

public:
    ~PVInstance();
};