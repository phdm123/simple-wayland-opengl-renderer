#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "platform.h"

static void registry_handle_global(void *data, struct wl_registry *registry, uint32_t name, const char *interface, uint32_t version) {
    if(strcmp(interface, wl_compositor_interface.name) == 0) {
        ((PlatformWindow*) data)->wl_compositor = wl_registry_bind(registry, name, &wl_compositor_interface, version);
    } else if(strcmp(interface, xdg_wm_base_interface.name) == 0) {
        ((PlatformWindow*) data)->xdg_wm_base = wl_registry_bind(registry, name, &xdg_wm_base_interface, version);
    }
}

static void registry_handle_global_remove(void *data, struct wl_registry *registry, uint32_t name) {

}

static void xdg_handle_ping(void *data, struct xdg_wm_base *xdg_wm_base, uint32_t serial) {
    xdg_wm_base_pong(((PlatformWindow*) data)->xdg_wm_base, serial);
}

static void xdg_handle_configure(void *data, struct xdg_surface *xdg_surface, uint32_t serial) {
    xdg_surface_ack_configure(((PlatformWindow*) data)->xdg_surface, serial);
}

// Listener for the wayland registry interface
static const struct wl_registry_listener registry_listener = {
	.global = registry_handle_global,
	.global_remove = registry_handle_global_remove,
};

// Listener for the wayland xdg_wm_base interface (Basically, what we need to be able to "pong" the interface's "ping" events)
static const struct xdg_wm_base_listener ping_listener = {
    .ping = xdg_handle_ping,
};

// Listener for the wayland xdg_surface interface (For the "configure" event)
static const struct xdg_surface_listener configure_listener = {
    .configure = xdg_handle_configure,
};

static PFNEGLGETPLATFORMDISPLAYEXTPROC          eglGetPlatformDisplayEXT = NULL;
static PFNEGLCREATEPLATFORMWINDOWSURFACEEXTPROC eglCreatePlatformWindowSurfaceEXT = NULL;

int platform_init(void) {
    eglGetPlatformDisplayEXT =          (PFNEGLGETPLATFORMDISPLAYEXTPROC) eglGetProcAddress("eglGetPlatformDisplayEXT");
    eglCreatePlatformWindowSurfaceEXT = (PFNEGLCREATEPLATFORMWINDOWSURFACEEXTPROC) eglGetProcAddress("eglCreatePlatformWindowSurfaceEXT");
    if(!eglGetPlatformDisplayEXT || !eglCreatePlatformWindowSurfaceEXT) {
        fprintf(stderr, "Failed to load EGL functions\n");
        return 0;
    }

    return 1;
}

PlatformWindow* platform_create_window(int width, int height, const char* win_title) {
    PlatformWindow* wl_window = malloc(sizeof(PlatformWindow));
    if(!wl_window) {
        fprintf(stderr, "Failed to allocate memory for window\n");
        return NULL;
    }

    memset(wl_window, 0, sizeof(PlatformWindow));
    wl_window->width = width;
    wl_window->height = height;

    //Connecting to the Wayland Compositor
    wl_window->wl_display = wl_display_connect(NULL);
    if(!wl_window->wl_display) {
        fprintf(stderr, "Failed to connect to Wayland Compositor\n");
        free(wl_window);
        return NULL;
    }

    //After connecting to the Wayland Compositor, we need to get a handle on the registry,
    // after doing that, it will bombard us with events to notify us of all available interfaces,
    // this process is synchronous and we need to wait for all the events to finish, so we need to use wl_display_roundtrip and use a callback
    // to wait for the server to send us all the events
    wl_window->wl_registry = wl_display_get_registry(wl_window->wl_display);
    wl_registry_add_listener(wl_window->wl_registry, &registry_listener, wl_window);
    if(wl_display_roundtrip(wl_window->wl_display) == -1) {
        fprintf(stderr, "Failed to get registry from Wayland Compositor\n");
        goto cleanup;
    }

    //With everything properly binded, we have to setup a listener to the xdg_wm_base, so we can listen for "ping" events
    // and answer with "pongs" (So we don't get "killed" for being unresponsive)
    if(xdg_wm_base_add_listener(wl_window->xdg_wm_base, &ping_listener, wl_window) == -1) {
        fprintf(stderr, "Failed to add listener to xdg_wm_base\n");
        goto cleanup;
    }

    //Now we can create our surface
    wl_window->wl_surface = wl_compositor_create_surface(wl_window->wl_compositor);

    // TODO: CHECK IF THIS CAN BE DONE AFTER SETTING UP ALL THE WAYLAND AND XDG STUFF!!!
    //Now, normally we would start the work to setup the xdg portion of the client, but in this case
    // we'll need a pit stop to setup EGL for our window, so we can use OpenGL later
    wl_window->egl_display = eglGetPlatformDisplayEXT(EGL_PLATFORM_WAYLAND_EXT, wl_window->wl_display, NULL);
    if(wl_window->egl_display == EGL_NO_DISPLAY) {
        fprintf(stderr, "Failed to get EGL Platform Display\n");
        goto cleanup;
    }

    EGLint major, minor;
    if(!eglInitialize(wl_window->egl_display, &major, &minor)) {
        fprintf(stderr, "Failed to initialize EGL\n");
        goto cleanup;
    }

    static const EGLint config_attribs[] = {
        EGL_SURFACE_TYPE,       EGL_WINDOW_BIT,
        EGL_RED_SIZE,           8,
        EGL_GREEN_SIZE,         8,
        EGL_BLUE_SIZE,          8,
        EGL_ALPHA_SIZE,         8,
        EGL_DEPTH_SIZE,         24,
        EGL_STENCIL_SIZE,       8,
        EGL_RENDERABLE_TYPE,  EGL_OPENGL_BIT,
        EGL_NONE
    };
    
    EGLConfig config;
    EGLint num_configs;
    if(!eglChooseConfig(wl_window->egl_display, config_attribs, &config, 1, &num_configs) || num_configs == 0) {
        fprintf(stderr, "Failed to choose EGL Config\n");
        goto cleanup;
    }

    eglBindAPI(EGL_OPENGL_API);
    
    static const EGLint context_attribs[] = {
        EGL_CONTEXT_MAJOR_VERSION, 3,
        EGL_CONTEXT_MINOR_VERSION, 3,
        EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,
        EGL_NONE
    };
    
    wl_window->egl_context = eglCreateContext(wl_window->egl_display, config, EGL_NO_CONTEXT, context_attribs);
    if(wl_window->egl_context == EGL_NO_CONTEXT) {
        fprintf(stderr, "Failed to create EGL Context\n");
        goto cleanup;
    }

    //Finally, we can attach EGL to our wl_surface with the given width and height
    wl_window->wl_egl_window = wl_egl_window_create(wl_window->wl_surface, width, height);
    
    wl_window->egl_surface = eglCreatePlatformWindowSurfaceEXT(wl_window->egl_display, config, wl_window->wl_egl_window, NULL);
    if(wl_window->egl_surface == EGL_NO_SURFACE) {
        fprintf(stderr, "Failed to create EGL Surface\n");
        goto cleanup;
    }

    if(!eglMakeCurrent(wl_window->egl_display, wl_window->egl_surface, wl_window->egl_surface, wl_window->egl_context)) {
        fprintf(stderr, "Failed to make EGL Current\n");
        goto cleanup;
    }

    printf("EGL successfully initialized: %s %d.%d\n", eglQueryString(wl_window->egl_display, EGL_VENDOR), major, minor);

    //Having finished our little side-quest to setup the OpenGL context to our window, we can return to wayland xdg role assignment
    wl_window->xdg_surface = xdg_wm_base_get_xdg_surface(wl_window->xdg_wm_base, wl_window->wl_surface);
    if(!wl_window->xdg_surface) {
        fprintf(stderr, "Failed to get XDG Surface\n");
        goto cleanup;
    }

    //Now that we have assigned an xdg_surface to our wl_surface, we also need to listen for "configure" events sent by the server
    // these need to be answered with an "ack_configure" response 
    if(xdg_surface_add_listener(wl_window->xdg_surface, &configure_listener, wl_window) == -1) {
        fprintf(stderr, "Failed to add listener to XDG Surface\n");
        goto cleanup;
    }

    //Now we can assign the xdg_toplevel role to our little surface (Basically, it becomes what we would expect of a normal OS window)
    // no decorations yet though...
    wl_window->xdg_toplevel = xdg_surface_get_toplevel(wl_window->xdg_surface);
    if(!wl_window->xdg_toplevel) {
        fprintf(stderr, "Failed to get XDG Toplevel Role for our Surface\n");
        goto cleanup;
    }

    xdg_toplevel_set_title(wl_window->xdg_toplevel, win_title);
    wl_surface_commit(wl_window->wl_surface);

    //Not strictly necessary, as platform_poll_events() should drain all the pending events for us,
    // however, we can do it synchronously with a roundtrip just for completeness sake
    wl_display_roundtrip(wl_window->wl_display);

    return wl_window;

    cleanup:
        wl_display_disconnect(wl_window->wl_display);
        free(wl_window);
        return NULL;
}

void platform_swap_buffers(PlatformWindow *wl_window) {
    eglSwapBuffers(wl_window->egl_display, wl_window->egl_surface);
}

void platform_poll_events(PlatformWindow *win) {
    wl_display_dispatch_pending(win->wl_display);
    wl_display_flush(win->wl_display);
}

void *platform_get_proc_address(const char *name) {
    return eglGetProcAddress(name);
}
bool platform_window_should_close(PlatformWindow *wl_window) {
    return wl_window->should_close;
}