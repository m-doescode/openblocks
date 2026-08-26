#include <cstdio>
#include <cstdlib>

#include <pwd.h>
#include <sys/types.h>
#include <unistd.h>

#include "platform.h"

namespace fs = std::filesystem;

fs::path platform::userDataDirectory() {
    // https://stackoverflow.com/a/26696759/16255372

    const char* homedir;

    if ((homedir = getenv("HOME")) == NULL) {
        homedir = getpwuid(getuid())->pw_dir;
    }

    // TODO: Use the correct XDG variable to find this
    return fs::path(homedir) / ".local/share/openblocks";
}

void platform::displayErrorMessage(std::string message) {
    fprintf(stderr, "FATAL ERROR: %s\n", message.c_str());
}