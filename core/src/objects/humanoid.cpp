#include "humanoid.h"
#include "objectmodel/type.h"

INSTANCE_IMPL(Humanoid)

InstanceType Humanoid::__buildType() {
    return make_instance_type<Humanoid>("Humanoid");
}