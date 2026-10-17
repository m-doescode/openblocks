#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <ranges>
#include <vector>

#include <libgen.h>
#include <limits.h>
#include <linux/limits.h>
#include <pwd.h>
#include <sys/types.h>
#include <sys/xattr.h>
#include <unistd.h>

#include "platform.h"
#include "util/utils.h"

namespace fs = std::filesystem;

void platform::displayErrorMessage(std::string message) {
    fprintf(stderr, "FATAL ERROR: %s\n", message.c_str());
}

static fs::path homeDir() {
    // https://stackoverflow.com/a/26696759/16255372

    const char* homedir;

    if ((homedir = getenv("HOME")) == NULL) {
        homedir = getpwuid(getuid())->pw_dir;
    }

    return homedir;
};

fs::path platform::userDataDirectory() {
    // TODO: Use the correct XDG variable to find this
    return homeDir() / ".local/share/openblocks";
}

std::filesystem::path platform::executableDirectory() {
    char exePath[PATH_MAX];
    ssize_t result = readlink("/proc/self/exe", exePath, PATH_MAX);
    if (result == -1) return {}; // Failed to get path

    return dirname(exePath);
}

std::vector<fs::path> platform::assetSearchPaths() {
    // Should search in the following order:
    // - home local share
    // - xdg share
    // - cwd (dev purposes)

    const char* env;

    fs::path home = homeDir();
    fs::path homeShare = (env = getenv("XDG_DATA_HOME"))
                                     ? env
                                     : home / ".local" / "share";
    std::string sysShare = (env = getenv("XDG_DATA_DIRS"))
                                       ? env
                                       : "/usr/local/share:/usr/share";

    std::vector<fs::path> paths{ homeShare / "openblocks" };
    for (auto path : std::views::split(sysShare, ":")) {
        paths.push_back(fs::path(util::view_to_string(path)) / "openblocks");
    }
    paths.push_back(std::filesystem::current_path());

    return paths;
}

std::string platform::transformHostPath(std::string internalPath) {
    if (!fs::exists(internalPath)) return internalPath;

    char hostPath[PATH_MAX];
    ssize_t result = getxattr(internalPath.c_str(), "user.document-portal.host-path", hostPath, PATH_MAX);

    // Error occurred or value is unset (maybe not in XDG portal)
    if (result < 0)
        return internalPath;

    return std::string(hostPath, result);
}