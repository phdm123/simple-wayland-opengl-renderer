#include "loader/gl_loader_linux.c"
#include "platform/platform.c"

#include <stdio.h>
#include <stdlib.h>

int main(void) {
    if(!platform_init()) {
        fprintf(stderr, "Failed to initialize platform\n");
        return EXIT_FAILURE;
    }

    PlatformWindow *opengl_window = platform_create_window(1200, 800, "My OpenGL Window");
    
    if(!gl_load_all((gl_loader_proc)platform_get_proc_address)) {
        fprintf(stderr, "Failed to load OpenGL functions\n");
        return EXIT_FAILURE;
    }

    while(!platform_window_should_close(opengl_window)) {
        printf("Begin Loop.\n");
            
            glClearColor(0.0f, 0.0f, 0.0f, 1.0f); //BLACK SCREEN
            glClear(GL_COLOR_BUFFER_BIT);
            
            platform_swap_buffers(opengl_window);
            platform_poll_events(opengl_window);
        printf("End Loop.\n");
    } 
    

    return EXIT_SUCCESS;
}