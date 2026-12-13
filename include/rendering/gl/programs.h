#ifndef _GAS_INCLUDE_RENDERING_GL_PROGRAMS_H
#define _GAS_INCLUDE_RENDERING_GL_PROGRAMS_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include "shaders.h"
#include <GLES3/gl32.h>
#include <GLES2/gl2ext.h>

#define _GAS_GL_PROGRAM_FUNC_LIST(X) \
    X(PFNGLCREATEPROGRAMPROC, glCreateProgram) \
    X(PFNGLATTACHSHADERPROC, glAttachShader) \
    X(PFNGLLINKPROGRAMPROC, glLinkProgram) \
    X(PFNGLGETPROGRAMIVPROC, glGetProgramiv) \
    X(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog) \
    X(PFNGLDELETEPROGRAMPROC, glDeleteProgram) \
    X(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation) \
    X(PFNGLUSEPROGRAMPROC, glUseProgram) \

#define X(type, name) type name;

/**
 * @struct gas_gl_program_funcs
 * @brief Represents every function required for programs.
*/
typedef struct gas_gl_program_funcs {
    _GAS_GL_PROGRAM_FUNC_LIST(X)
} gas_gl_program_funcs;

#undef X

/**
 * @brief Loads every function required for programs.
 *
 * @return The loaded program functions.
*/
gas_gl_program_funcs gas_gl_discover_program_funcs();

/**
 * @struct gas_gl_program
 * @brief Represents a program that can be used to render or compute.
 */
typedef struct gas_gl_program {
    /**< The program functions. */
    gas_gl_program_funcs* funcs;

    /**< OpenGL id of program. */
    GLuint id;
} gas_gl_program;

/**
 * @brief Creates a program, ready to be ran.
 *
 * @param[in] num_shaders The number of shaders given in the array.
 * @param[in] shaders The array of shaders to link into a program.
 * @param[in] funcs The functions required for programs.
 * @return The created program that can be ran.
 *
 * @warning After use, program must be destroyed by gas_gl_delete_program.
 * @see gas_gl_delete_program
 */
gas_gl_program gas_gl_create_program(const size_t num_shaders, gas_gl_shader* shaders, gas_gl_program_funcs* funcs);

/**
 * @brief Deletes a program from memory.
 *
 * @param[in] program The program to delete.
 */
void gas_gl_delete_program(gas_gl_program* program);

/**
 * @brief Sets a program as the currently used program.
 *
 * @param[in] program The program to set to use.
 */
void gas_gl_use_program(gas_gl_program* program);

#endif
