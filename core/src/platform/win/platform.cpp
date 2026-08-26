#include <cstdio>
#include <cstdlib>
#include <string>

#include <shlobj.h>
#include <wincon.h>
#include <winuser.h>

#include "platform.h"
#include "panic.h"

namespace fs = std::filesystem;

fs::path platform::userDataDirectory() {
    CHAR localAppData[MAX_PATH];
    int status = SHGetFolderPathA(NULL, CSIDL_LOCAL_APPDATA, NULL, 0,
                                  localAppData);
    if (status != 0) {
        platform::displayErrorMessage("Failed to find local appdata folder");
        panic();
    }
    return fs::path(localAppData) / "openblocks";
}

void platform::displayErrorMessage(std::string message) {
    fprintf(stderr, "FATAL ERROR: %s\n", message.c_str());
    if (!GetConsoleWindow())
        MessageBoxA(NULL, message.c_str(), "Fatal Error", MB_OK | MB_ICONERROR);
}