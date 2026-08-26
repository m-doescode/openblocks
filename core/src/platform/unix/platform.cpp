#include <cstdio>
#include <cstdlib>

#include <pwd.h>
#include <sys/types.h>
#include <unistd.h>

#include "platform.h"

std::string platform::userDataDirectory() {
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