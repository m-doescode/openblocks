#include "logger.h"
#include "panic.h"
#include "platform.h"

static std::string logsDirectoryString() { return platform::userDataDirectory().string() + "/logs"; }

bool trySafeAbort = false;
void panic() {
    // We've already been here, safe aborting has failed.
    if (trySafeAbort) abort();
    trySafeAbort = true;

#ifdef NDEBUG
    platform::displayErrorMessage(std::string(
                "A fatal error has occurred and Openblocks had to shut down.\n\
The currently open document will be attempted to be saved, and logs will be written to " +
                logsDirectoryString()));
#endif

    // Finalize logger
    Logger::finish();

    // TODO: Autosave document

    abort();
}
