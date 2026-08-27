#include <cstdio>
#include <cstdlib>
#include <string>

#include <libloaderapi.h>
#include <shlobj.h>
#include <wincon.h>
#include <winuser.h>

#include "panic.h"
#include "platform.h"

namespace fs = std::filesystem;

void platform::displayErrorMessage(std::string message) {
    fprintf(stderr, "FATAL ERROR: %s\n", message.c_str());
    if (!GetConsoleWindow())
        MessageBoxA(NULL, message.c_str(), "Fatal Error", MB_OK | MB_ICONERROR);
}

fs::path platform::userDataDirectory() {
    WCHAR localAppData[MAX_PATH];
    int status = SHGetFolderPathW(NULL, CSIDL_LOCAL_APPDATA, NULL, 0,
                                  localAppData);
    if (status != 0) {
        platform::displayErrorMessage("Failed to find local appdata folder");
        panic();
    }
    return fs::path(localAppData) / "openblocks";
}

std::filesystem::path platform::executableDirectory() {
    WCHAR exePath[MAX_PATH];
    GetModuleFileNameW(NULL, exePath, MAX_PATH);
    return fs::path(exePath).parent_path();
}

std::vector<fs::path> platform::assetSearchPaths() {
    // Should search in the following order:
    // - $(exe path)
    // - $(exe path)/../share/openblocks
    // - cwd (dev purposes)

    fs::path exePath = executableDirectory();

    return { exePath, exePath.parent_path() / "share" / "openblocks",
             std::filesystem::current_path() };
}

std::string platform::transformHostPath(std::string internalPath) {
    return internalPath;
}