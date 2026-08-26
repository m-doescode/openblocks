#pragma once

#include <filesystem>
#include <string>

// Collection of platform-dependent APIs

namespace platform {
// Gets the local data directory under the user's home directory
// Windows: %localappdata%/openblocks
// Linux: ~/.local/share/openblocks
std::filesystem::path userDataDirectory();

// Displays an error message box on Windows, or prints to eprintf
void displayErrorMessage(std::string message);
}; // namespace platform