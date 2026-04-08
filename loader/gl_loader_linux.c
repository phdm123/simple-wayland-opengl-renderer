#include <GL/glcorearb.h>

typedef void* (*gl_loader_proc)(const char* name);

PFNGLCREATESHADERPROC           glCreateShader;
PFNGLSHADERSOURCEPROC           glShaderSource;
PFNGLCOMPILESHADERPROC          glCompileShader;
PFNGLCREATEPROGRAMPROC          glCreateProgram;
PFNGLATTACHSHADERPROC           glAttachShader;
PFNGLLINKPROGRAMPROC            glLinkProgram;
PFNGLDELETESHADERPROC           glDeleteShader;
PFNGLCLEARCOLORPROC             glClearColor;
PFNGLCLEARPROC                  glClear;
PFNGLUSEPROGRAMPROC             glUseProgram;
PFNGLPOINTSIZEPROC              glPointSize;
PFNGLDRAWARRAYSPROC             glDrawArrays;

/**
 * @brief Loads all OpenGL functions from the GPU using the given loader function.
 *
 * @param load A function that takes a string and returns a pointer to the
 *          corresponding OpenGL function.
 *
 * @return 1 if all functions were successfully loaded, 0 otherwise.
 */
int gl_load_all(gl_loader_proc load) {
    glCreateShader  = (PFNGLCREATESHADERPROC)   load("glCreateShader");
    glShaderSource  = (PFNGLSHADERSOURCEPROC)   load("glShaderSource");
    glCompileShader = (PFNGLCOMPILESHADERPROC)  load("glCompileShader");
    glCreateProgram = (PFNGLCREATEPROGRAMPROC)  load("glCreateProgram");
    glAttachShader  = (PFNGLATTACHSHADERPROC)   load("glAttachShader");
    glLinkProgram   = (PFNGLLINKPROGRAMPROC)    load("glLinkProgram");
    glDeleteShader  = (PFNGLDELETESHADERPROC)   load("glDeleteShader");
    glClearColor    = (PFNGLCLEARCOLORPROC)     load("glClearColor");
    glClear         = (PFNGLCLEARPROC)          load("glClear");
    glUseProgram    = (PFNGLUSEPROGRAMPROC)     load("glUseProgram");
    glPointSize     = (PFNGLPOINTSIZEPROC)      load("glPointSize");
    glDrawArrays    = (PFNGLDRAWARRAYSPROC)     load("glDrawArrays");

    if (!glCreateShader  || !glShaderSource  || !glCompileShader ||
        !glCreateProgram || !glAttachShader  || !glLinkProgram   ||
        !glDeleteShader  || !glClearColor    || !glClear         ||
        !glUseProgram    || !glPointSize     || !glDrawArrays) {
        return 0;
    }

    return 1;
}

/**
 * @brief Loads a single OpenGL function from the GPU using the given loader function.
 *
 * @param load A function that takes a string and returns a void pointer to the
 *          corresponding OpenGL function, the pointer should be cast to the correct type
 *          by the caller.
 * @param name The name of the OpenGL function to load.
 * @return A void pointer to the loaded OpenGL function, or NULL if the function could not be loaded.
 */
void* gl_load_proc(gl_loader_proc load, const char* name) {
    void* procedure = load(name);
    return procedure;
}