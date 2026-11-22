#include <memory>

#include "objects/datamodel.h"
#include "objects/joint/jointinstance.h"
#include "objects/part/basepart.h" // IWYU pragma: keep
#include "objects/service/workspace.h"
#include "snap.h"
#include "types/cframe.h"

INSTANCE_IMPL(Snap)

InstanceType Snap::__buildType() {
    return make_instance_type<Snap, JointInstance>("Snap");
}

Snap::~Snap() {}