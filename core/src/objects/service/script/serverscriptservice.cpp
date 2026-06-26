#include "objectmodel/type.h"
#include "objects/datamodel.h"
#include "objects/script.h"
#include "objects/service/workspace.h"
#include "serverscriptservice.h"

INSTANCE_IMPL(ServerScriptService)

InstanceType ServerScriptService::__buildType() {
    return make_instance_type<ServerScriptService>(
        "ServerScriptService", INSTANCE_SERVICE | INSTANCE_NOTCREATABLE,
        set_explorer_icon("server-scripts"));
}

ServerScriptService::~ServerScriptService() = default;

void ServerScriptService::InitService() {
    if (initialized)
        return;
    initialized = true;
}

void ServerScriptService::OnRun() {
    auto workspace = dataModel()->GetService<Workspace>();
    for (auto&& it : workspace->GetDescendants()) {
        if (!it->IsA<Script>())
            continue;
        it->CastTo<Script>().expect()->Run();
    }

    for (auto&& it : GetDescendants()) {
        if (!it->IsA<Script>())
            continue;
        it->CastTo<Script>().expect()->Run();
    }
}