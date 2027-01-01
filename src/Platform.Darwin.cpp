#include "Platform.h"

#include <crt_externs.h>
#include <dlfcn.h>

#include <string_view>

#include <CloverNT/API/Exception.hpp>

namespace ndt::platform {

bool guardedDestroy(void (*dtor)(void*, int), void* session) {
    if (!dtor || !session)
        return false;
    try {
        CloverNT::GuardHardwareFault([&] { dtor(session, 1); });
        return true;
    } catch (...) {
        return false;
    }
}

void pinSelfModule() {
    Dl_info info{};
    if (::dladdr(reinterpret_cast<const void*>(&pinSelfModule), &info) == 0 || !info.dli_fname)
        return;
    // RTLD_NODELETE on an already-loaded image marks it non-unloadable; the extra reference is intentionally kept.
    ::dlopen(info.dli_fname, RTLD_NOW | RTLD_NOLOAD | RTLD_NODELETE);
}

bool isBrowserProcess() {
    const int* const    argcPtr = _NSGetArgc();
    char* const* const* argvPtr = _NSGetArgv();
    if (!argcPtr || !argvPtr || !*argvPtr)
        return true;
    const int    argc = *argcPtr;
    char* const* argv = *argvPtr;
    for (int i = 1; i < argc; ++i) {
        if (argv[i] && std::string_view(argv[i]).starts_with("--type="))
            return false;
    }
    return true;
}

} // namespace ndt::platform
