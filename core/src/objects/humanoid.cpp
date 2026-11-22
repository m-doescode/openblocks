#include "humanoid.h"
#include "objectmodel/type.h"
#include "objects/part/basepart.h"

INSTANCE_IMPL(Humanoid)

InstanceType Humanoid::__buildType() {
    return make_instance_type<Humanoid>("Humanoid",
                                        set_explorer_icon("humanoid"));
}

void Humanoid::OnParentUpdated(nullable std::shared_ptr<Instance> oldParent,
                               nullable std::shared_ptr<Instance> newParent) {
    if (newParent != nullptr) {
        auto torso = newParent->FindFirstChild("Torso");
        if (!torso->IsA<BasePart>()) return;
        auto assembly = torso->CastTo<BasePart>().expect()->physicsAssembly();
        // if (assembly) assembly->rebuild();
    }
}
