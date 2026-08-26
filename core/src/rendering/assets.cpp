#include <filesystem>

#include "assets.h"
#include "platform.h"

static bool exists(std::string path) { return std::filesystem::exists(path); }

std::string resolveAssetPath(std::string path) {
    // TODO: Use paths here instead
    std::string dataDir = platform::userDataDirectory().string();

    // Check current directory
    if (exists(path)) return path;

    // Local user overrides
    if (exists(dataDir + "/" + path)) return dataDir + "/" + path;

    // POSIX default system paths
#if defined(_POSIX_VERSION) || defined(__linux) || defined(__linux__) ||       \
            defined(__unix__)
    if (exists("/usr/share/openblocks/" + path))
        return "/usr/share/openblocks/" + path;

    if (exists("/app/share/openblocks/" + path))
        return "/app/share/openblocks/" + path;
#endif

    // Needed for CPack release, check ../share directory
    // TODO: Make this based on executable's location, not current path
    if (exists("../share/openblocks/" + path))
        return "../share/openblocks/" + path;

    return ""; // Not found
}