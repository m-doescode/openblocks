#include <memory>
#include <set>
#include <vector>

#include "logger.h"
#include "model.h"
#include "objectmodel/type.h"
#include "objects/joint/jointinstance.h"
#include "objects/part/basepart.h"
#include "physics/assembly.h"
#include "util/shared.h"
#include "util/utils.h"

INSTANCE_IMPL(Model)

InstanceType Model::__buildType() {
    return make_instance_type<Model>("Model", set_explorer_icon("model"),
                                     def_method("MoveTo", &Model::MoveTo));
}

Model::~Model() = default;

std::shared_ptr<BasePart> findPrimaryPart(std::shared_ptr<Model> model) {
    auto torso = model->FindFirstChild("Torso");
    if (torso && torso->IsA<BasePart>())
        return std::dynamic_pointer_cast<BasePart>(torso);
    auto first = model->FindFirstChildWhichIsA<BasePart>();
    return first;
}

std::vector<std::shared_ptr<BasePart>>
collectParts(std::shared_ptr<Model> model) {
    std::vector<std::shared_ptr<BasePart>> parts;
    for (auto obj : model->GetDescendants()) {
        if (obj->IsA<BasePart>()) {
            parts.push_back(std::dynamic_pointer_cast<BasePart>(obj));
        }
    }
    return parts;
}

void breakOuterJoints(std::vector<std::shared_ptr<BasePart>> parts) {
    // Collect every internal joint from every assembly of every part
    // Breaks any that point outside the "parts" list

    std::set<std::shared_ptr<BasePart>> partsSet = util::vec_to_set(parts);
    std::set<std::shared_ptr<physics::PhysicsAssembly>> assemblies;
    std::set<std::shared_ptr<JointInstance>> joints;

    for (auto& part : partsSet) {
        assemblies.insert(part->physicsAssembly());
    }

    // for (auto& assembly : assemblies) {
    //     for (auto& joint : assembly->getInternalJoints()) {
    //         joints.insert(joint);
    //     }
    // }

    for (auto& joint : joints) {
        if (!partsSet.contains(joint->part0()) ||
            !partsSet.contains(joint->part1())) {
            joint->Destroy();
        }
    }
}

// TODO: Add tests for this function (and above)
void Model::MoveTo(Vector3 position) {
    // TODO: For now, this is hard-coded. In the future, use the PrimaryPart
    // property and fallback to an algorithm
    auto primaryPart = findPrimaryPart(util::shared(this));
    if (primaryPart == nullptr) {
        Logger::debug("Could not determine PrimaryPart. Bailing out...");
        return;
    }

    auto parts = collectParts(util::shared(this));

    // TODO: Handle the eventuality that this is going to be called on an
    // unwordly part that does not have an assembly, hence this method cannot be
    // used
    // [...] Maybe PhysicsAssembly should always be available on part, but its
    // backing Jolt type only conditionally?
    if (primaryPart->physicsAssembly() == nullptr) {
        Logger::error("MoveTo was called on a Model that is not parented to a "
                      "workspace. This is currently broken");
        return;
    }

    breakOuterJoints(parts);

    Vector3 originalPosition = primaryPart->position();
    std::set<std::shared_ptr<physics::PhysicsAssembly>> assemblies;
    std::set<std::shared_ptr<JointInstance>> joints;

    for (auto& part : parts) {
        assemblies.insert(part->physicsAssembly());
    }

    // for (auto& assembly : assemblies) {
    //     Logger::debug("op: {}, diff: {}, result: {}",
    //                   originalPosition.ToString(), position.ToString(),
    //                   (position - originalPosition).ToString());
    //     assembly->moveBy(position - originalPosition);
    // }
}