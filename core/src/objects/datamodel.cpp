#include <cstdio>
#include <fstream>
#include <memory>
#include <optional>

#include <pugixml.hpp>

#include "datamodel.h"
#include "logger.h"
#include "objectmodel/type.h"
#include "objects/base/instance.h"
#include "objects/base/refstate.h"
#include "objects/base/service.h"
#include "objects/meta.h"
#include "objects/service/script/serverscriptservice.h"
#include "objects/service/workspace.h"
#include "panic.h"
#include "serialization/xml.h"
#include "types/ref.h"
#include "types/value.h"
#include "version.h"

INSTANCE_IMPL(DataModel)

int _dbgDataModelDestroyCount = 0;

InstanceType DataModel::__buildType() {
    return make_instance_type<DataModel>(
                "DataModel", INSTANCE_SERVICE | INSTANCE_NOTCREATABLE);
}

DataModel::DataModel() { this->name = "Place"; }

DataModel::~DataModel() {
    _dbgDataModelDestroyCount++;
#ifndef NDEBUG
    fprintf(stderr, "Datamodel successfully destroyed\n");
#endif
}

void DataModel::Init(bool runMode) {
    // Create default services
    GetService<Workspace>();
    GetService<ServerScriptService>();

    // Init all services
    for (auto [_, service] : this->services) {
        service->InitService();
    }

    // Deterministic run order
    if (!runMode) return;

    if (auto service = FindService<Workspace>()) service->OnRun();
    if (auto service = FindService<ServerScriptService>()) service->OnRun();
}

void DataModel::TickServices(bool running) {
    for (auto&& [_, service] : this->services) {
        if (running) service->GameTick();
        // Run render tick after game tick to fix this bug:
        // Camera's focus CFrame is set to track Part's position, because
        // RenderTick was executing *before* GameTick, this would cause it to
        // lag behind
        service->RenderTick();
    }
}

void DataModel::SaveToFile(std::optional<std::string> path) {
    if (!path.has_value() && !this->currentFile.has_value()) {
        Logger::fatalError(
                    "Cannot save DataModel because no path was provided.");
        panic();
    }

    std::string target =
                path.has_value() ? path.value() : this->currentFile.value();

    std::ofstream outStream(target);

    pugi::xml_document doc;
    pugi::xml_node root = doc.append_child("openblocks");
    root.append_attribute("version").set_value(BUILD_VERSION);
    root.append_attribute("build").set_value(BUILD_COMMIT_HASH);

    for (std::shared_ptr<Instance> child : this->GetChildren()) {
        xml::serializeInstance(root, child);
    }

    doc.save(outStream);
    currentFile = target;
    name = target;
    Logger::info("Place saved successfully");
}

std::shared_ptr<DataModel> DataModel::LoadFromFile(std::string path) {
    std::ifstream inStream(path);
    pugi::xml_document doc;
    doc.load(inStream);

    pugi::xml_node rootNode = doc.child("openblocks");
    std::shared_ptr<DataModel> newModel = new_instance<DataModel>();
    RefStateDeserialize state = std::make_shared<__RefStateDeserialize>();

    for (pugi::xml_node childNode : rootNode.children("Item")) {
        // Make sure the class hasn't already been deserialized
        std::string className = childNode.attribute("class").value();

        // TODO: Make this push its children into the first service, or however
        // it is actually done in the thing for parity
        if (newModel->services.count(className) != 0) {
            Logger::fatalError("Service {} defined multiple times in file",
                               className);
            continue;
        }

        auto result = Instance::Deserialize(childNode, state);
        if (result.isError()) {
            Logger::error("Failed to deserialize service: {}",
                          result.errorMessage().value());
            continue;
        }

        auto service = result.expect();
        newModel->AddChild(service);
        newModel->services[className] =
                    std::dynamic_pointer_cast<Service>(service);
    }

    newModel->currentFile = path;
    newModel->Init();

    return newModel;
}

result<std::shared_ptr<Service>, NoSuchService>
DataModel::GetService(std::string className) {
    if (services.count(className) != 0)
        return std::dynamic_pointer_cast<Service>(services[className]);

    if (!INSTANCE_MAP[className] ||
        ~(INSTANCE_MAP[className]->flags &
          (INSTANCE_NOTCREATABLE | INSTANCE_SERVICE)) == 0) {
        return NoSuchService(className);
    }

    services[className] = std::dynamic_pointer_cast<Service>(
                INSTANCE_MAP[className]->constructor.value()());
    AddChild(std::dynamic_pointer_cast<Instance>(services[className]));
    services[className]->InitService();

    return std::dynamic_pointer_cast<Service>(services[className]);
}

result<nullable std::shared_ptr<Service>, NoSuchService>
DataModel::FindService(std::string className) {
    if (services.count(className) != 0)
        return std::dynamic_pointer_cast<Service>(services[className]);

    if (!INSTANCE_MAP[className] ||
        ~(INSTANCE_MAP[className]->flags &
          (INSTANCE_NOTCREATABLE | INSTANCE_SERVICE)) == 0) {
        return NoSuchService(className);
    }

    return nullptr;
}

std::shared_ptr<DataModel> DataModel::CloneModel() {
    RefStateClone state = std::make_shared<__RefStateClone>();
    std::shared_ptr<DataModel> newModel = DataModel::New();

    // Copy properties
    for (std::string property : GetProperties()) {
        PropertyMeta meta = GetPropertyMeta(property).expect();

        if (meta.flags & (PROP_READONLY | PROP_NOSAVE)) continue;

        // Update std::shared_ptr<Instance> properties using map above
        if (meta.type.descriptor == &InstanceRef::TYPE) {
            std::weak_ptr<Instance> refWeak =
                        GetProperty(property)
                                    .expect()
                                    .to<std::shared_ptr<Instance>>();
            if (refWeak.expired()) continue;

            auto ref = refWeak.lock();
            auto remappedRef =
                        state->remappedInstances[ref]; // TODO: I think this is
                                                       // okay? Maybe?? Add null
                                                       // check?

            if (remappedRef) {
                // If the instance has already been remapped, set the new value
                newModel->SetProperty(property, Value::from(remappedRef))
                            .expect();
            } else {
                // Otheriise, queue this property to be updated later, and keep
                // its current value
                auto& refs = state->refsAwaitingRemap[ref];
                refs.push_back(std::make_pair(newModel, property));
                state->refsAwaitingRemap[ref] = refs;

                newModel->SetProperty(property, Value::from(ref)).expect();
            }
        } else {
            Value value = GetProperty(property).expect();
            newModel->SetProperty(property, value).expect();
        }
    }

    // Remap self
    state->remappedInstances[shared_from_this()] = newModel;

    // Remap queued properties
    for (std::pair<std::shared_ptr<Instance>, std::string> ref :
         state->refsAwaitingRemap[shared_from_this()]) {
        ref.first->SetProperty(ref.second, Value::from(newModel)).expect();
    }

    // Clone services
    for (std::shared_ptr<Instance> child : GetChildren()) {
        auto result = child->Clone(state);
        if (!result) continue;

        newModel->AddChild(result);

        // Special case: Ignore instances parented to DataModel which are not
        // services
        if (child->GetType().flags & INSTANCE_SERVICE) {
            newModel->services[child->GetType().className] =
                        std::dynamic_pointer_cast<Service>(result);
        }
    }

    return newModel;
}