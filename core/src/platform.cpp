#include <filesystem>

#include "panic.h"
#include "platform.h"

// GNU/Linux implementation
#if defined(_POSIX_VERSION) || defined(__linux) || defined(__linux__) ||       \
            defined(__unix__)

#include <cstdio>
#include <cstdlib>

#include <pwd.h>
#include <sys/types.h>
#include <unistd.h>

std::string platform::getProgramDataDir() {
    // https://stackoverflow.com/a/26696759/16255372

    const char* homedir;

    if ((homedir = getenv("HOME")) == NULL) {
        homedir = getpwuid(getuid())->pw_dir;
    }

    return std::string(homedir) + "/.local/share/openblocks";
}

void platform::displayErrorMessage(std::string message) {
    fprintf(stderr, "FATAL ERROR: %s\n", message.c_str());
}

#endif // GNU/Linux

// Windows implementation
#if defined(WIN32) || defined(_WIN32) || defined(__WIN32__) || defined(__NT__)

#include <cstdio>
#include <cstdlib>

#include <shlobj.h>
#include <wincon.h>
#include <winuser.h>

std::string platform::getProgramDataDir() {
    CHAR localAppData[MAX_PATH];
    int status = SHGetFolderPathA(NULL, CSIDL_LOCAL_APPDATA, NULL, 0,
                                  localAppData);
    if (status != 0) {
        platform::displayErrorMessage("Failed to find local appdata folder");
        panic();
    }
    return std::string(localAppData) + "/openblocks";
}

void platform::displayErrorMessage(std::string message) {
    fprintf(stderr, "FATAL ERROR: %s\n", message.c_str());
    if (!GetConsoleWindow())
        MessageBoxA(NULL, message.c_str(), "Fatal Error", MB_OK | MB_ICONERROR);
}

#endif // WIN32

std::string platform::getProgramLogsDir() { return platform::getProgramDataDir() + "/logs"; }

void platform::initProgramDataDir() {
    std::filesystem::create_directories(platform::getProgramDataDir());
}

void platform::initProgramLogsDir() {
    std::filesystem::create_directories(platform::getProgramLogsDir());
}
