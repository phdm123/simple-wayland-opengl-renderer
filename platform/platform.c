#if defined(_WIN32)

#include "windows/platform_win32.c"

#elif defined (__linux__)

#include "platform_linux_wayland.c"

#else 
#error "Unsupported Platform"
#endif