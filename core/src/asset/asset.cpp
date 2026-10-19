#include <filesystem>
#include <optional>

#include "asset.h"
#include "logger.h"
#include "panic.h"
#include "platform.h"

namespace fs = std::filesystem;

static bool exists(std::string path) { return std::filesystem::exists(path); }

static fs::path findAssetsDir() {
    static std::optional<fs::path> dirPath;
    if (dirPath) return *dirPath;

    auto paths = platform::assetSearchPaths();

    for (auto& path : paths) {
        if (fs::exists(path / "assets")) {
            dirPath = path;
            Logger::debug("Found assets at: {}", path.string());
            return path;
        }
    }

    Logger::fatalError("Failed to find assets directory. Please check "
                       "installation location and reinstall if necessary");
    Logger::debug("Search paths:");
    for (auto& path : paths)
        Logger::debug("  - {}", (path / "assets").string());
    panic();
}

std::string asset::resolvePath(std::string path) {
    fs::path assetsDir = findAssetsDir();

    if (fs::exists(assetsDir / path)) {
        return (assetsDir / path).string();
    }

    return ""; // Not found
}