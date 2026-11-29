#pragma once

namespace ndt::platform {

bool guardedDestroy(void (*dtor)(void*, int), void* session);

void pinSelfModule();

bool isBrowserProcess();

} // namespace ndt::platform
