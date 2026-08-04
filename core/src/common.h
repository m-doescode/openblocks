#pragma once
#include <functional>
#include <memory>

#include "handles.h"
#include "objects/base/instance.h"
#include "objects/datamodel.h"
#include "objects/service/workspace.h"

class Instance;
typedef std::function<void(std::shared_ptr<Instance> object,
                           nullable std::shared_ptr<Instance> oldParent,
                           nullable std::shared_ptr<Instance> newParent)>
            HierarchyPreUpdateHandler;
typedef std::function<void(std::shared_ptr<Instance> object,
                           nullable std::shared_ptr<Instance> oldParent,
                           nullable std::shared_ptr<Instance> newParent)>
            HierarchyPostUpdateHandler;
typedef std::function<void(std::shared_ptr<Instance> instance,
                           std::string property, Value newValue)>
            PropertyUpdateHandler;

// TEMPORARY COMMON DATA FOR VARIOUS INTERNAL COMPONENTS

extern std::shared_ptr<DataModel> gDataModel;
extern std::shared_ptr<DataModel> editModeDataModel;
inline std::shared_ptr<Workspace> gWorkspace() {
    return std::dynamic_pointer_cast<Workspace>(
                gDataModel->services["Workspace"]);
}
extern std::optional<HierarchyPreUpdateHandler> hierarchyPreUpdateHandler;
extern std::optional<HierarchyPostUpdateHandler> hierarchyPostUpdateHandler;
extern Handles editorToolHandles;

void sendPropertyUpdatedSignal(std::shared_ptr<Instance> instance,
                               std::string property, Value newValue);
void addPropertyUpdateListener(PropertyUpdateHandler handler);