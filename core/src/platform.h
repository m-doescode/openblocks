#pragma once

#include <filesystem>
#include <string>
#include <vector>

// Collection of platform-dependent APIs

namespace platform {
// Gets the local data directory under the user's home directory
// Windows: %localappdata%/openblocks
// Linux: ~/.local/share/openblocks
std::filesystem::path userDataDirectory();

// Displays an error message box on Windows, or prints to eprintf
void displayErrorMessage(std::string message);

// Gets the directory the executable is stored under
std::filesystem::path executableDirectory();

// Returns a list of paths to search for assets under
// Windows (example): %localappdata%/openblocks, $(exe dir)/../share
// Linux (example): ~/.local/share/openblocks, /usr/share/openblocks
std::vector<std::filesystem::path> assetSearchPaths();

// Transforms an XDG portal path to the host path for displaying
// to the user. Is a no-op on Windows and non-XDG platforms
std::string transformHostPath(std::string internalPath);
}; // namespace platform