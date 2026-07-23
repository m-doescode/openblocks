#include <memory>

#include "logger.h"
#include "objects/datamodel.h"
#include "panic.h"
#include "service.h"

// Fail if parented to non-datamodel, otherwise lock parent
void Service::OnParentUpdated(nullable std::shared_ptr<Instance> oldParent,
                              nullable std::shared_ptr<Instance> newParent) {
    if (!newParent || newParent->GetType() != DataModel::Type()) {
        Logger::fatalError("Service {} was parented to object of type {}",
                           GetType().className,
                           newParent ? newParent->GetType().className : "NULL");
        panic();
    }

    // Prevent parent from being updated
    parentLocked = true;
}

void Service::InitService() {}

void Service::OnRun() {}

void Service::GameTick() {}

void Service::RenderTick() {}