#include "Platform.h"

#include <dlfcn.h>
#include <fcntl.h>
#include <unistd.h>

#include <string_view>

#include <CloverNT/API/Exception.hpp>

namespace ndt::platform {

bool guardedDestroy(void (*dtor)(void*, int), void* session) {
    if (!dtor || !session)
        return false;
    try {
        CloverNT::guardVeh([&] { dtor(session, 1); }); // fault -> StructuredException
        return true;
    } catch (...) {
        return false;
    }
}

void pinSelfModule() {
    Dl_info info{};
    if (::dladdr(reinterpret_cast<const void*>(&pinSelfModule), &info) == 0 || !info.dli_fname)
        return;
    // RTLD_NODELETE on an already-loaded object marks it non-unloadable; the extra reference is intentionally kept.
    ::dlopen(info.dli_fname, RTLD_NOW | RTLD_NOLOAD | RTLD_NODELETE);
}

bool isBrowserProcess() {
    const int fd = ::open("/proc/self/cmdline", O_RDONLY | O_CLOEXEC);
    if (fd < 0)
        return true;
    char    buf[8192];
    ssize_t n = ::read(fd, buf, sizeof(buf));
    ::close(fd);
    if (n <= 0)
        return true;
    for (std::string_view rest(buf, static_cast<std::size_t>(n)); !rest.empty();) {
        const auto             end = rest.find('\0');
        const std::string_view arg = rest.substr(0, end);
        if (arg.starts_with("--type="))
            return false;
        if (end == std::string_view::npos)
            break;
        rest.remove_prefix(end + 1);
    }
    return true;
}

} // namespace ndt::platform
