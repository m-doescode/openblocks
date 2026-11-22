#include <memory>

#include "objectmodel/type.h"
#include "objects/datamodel.h"
#include "objects/joint/jointinstance.h"
#include "objects/part/basepart.h" // IWYU pragma: keep
#include "objects/service/workspace.h"
#include "types/cframe.h"
#include "weld.h"

INSTANCE_IMPL(Weld)

InstanceType Weld::__buildType() {
    return make_instance_type<Weld, JointInstance>("Weld",
                                                   set_explorer_icon("weld"));
}

Weld::~Weld() {}