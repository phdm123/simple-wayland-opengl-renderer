#ifndef PLATFORM_H
#define PLATFORM_H

#include <stdbool.h>
#include <wayland-client-protocol.h>

#if defined (_WIN32)

#include <windows.h>

#elif defined (__linux__)

#include <wayland-client.h>
#include "xdg_protocol.h"
#include <wayland-egl.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>

#else
#error "Unsupported Platform"
#endif

typedef enum {
    KEY_EMPTY = 0,
    KEY_ESCAPE = 1,
} PlatformKeys;

typedef enum {
    KEY_RELEASED,
    KEY_PRESSED
} PlatformKeyState;

typedef struct PlatformWindow {
    #if defined (_WIN32)
        HWND        hwnd;
        HDC         hdc;
        HGLRC       hglrc;

    #elif defined (__linux__)
        //This is the EGL (basically linux platform specific implementation of opengl) 
        // stuff we'll need to create an opengl context
        EGLDisplay  egl_display;
        EGLSurface  egl_surface;
        EGLContext  egl_context;

        //Here comes Wayland Client Stuff we need...
        struct wl_display       *wl_display; // Our connection to the compositor
        struct wl_registry      *wl_registry; // The global registry object, used for global bindings so we get a handle on the server side functionality
        struct wl_compositor    *wl_compositor; // The global compositor (the compositor's... compositor) object, used for creating surfaces (aka wl_surface)
        struct wl_surface       *wl_surface; // Our window's surface

        //XDG Wayland Extension Stuff
        struct xdg_wm_base      *xdg_wm_base; // The base global interface for the xdg extension
        struct xdg_surface      *xdg_surface; // The xdg surface, which will be used to asign a role (e.g toplevel) to our wl_surface
        struct xdg_toplevel     *xdg_toplevel; // This is what assigns the toplevel role to our wl_surface

        //Finally, the Wayland EGL bridge we'll need
        struct wl_egl_window    *wl_egl_window; //
        
    #else
        #error "Unsupported Platform"
    #endif

        bool        should_close;
        int         width;
        int         height;

        void (*framebuffer_size_callback)(struct PlatformWindow* win, int width, int height);
        bool keys[512];
} PlatformWindow;


int platform_init(void);
void platform_deinit(void);


PlatformWindow* platform_create_window(int width, int height, const char* win_title);
bool platform_window_should_close(PlatformWindow* win);
void platform_window_close(PlatformWindow* win);


void platform_swap_buffers(PlatformWindow* win);
void platform_set_window_resized_callback(PlatformWindow* win, 
    void (*callback)(struct PlatformWindow* win, int width, int height));


void* platform_get_proc_address(const char* name);


void platform_poll_events(PlatformWindow* win);
int platform_get_key(PlatformWindow* win, int key);


#endif // PLATFORM_H