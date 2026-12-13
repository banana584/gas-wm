#include "../../../include/rendering/gl/programs.h"

#define X(type, name) funcs.name = (type)eglGetProcAddress(#name);

gas_gl_program_funcs gas_gl_discover_program_funcs() {
    gas_gl_program_funcs funcs = {0};

    _GAS_GL_PROGRAM_FUNC_LIST(X)

    return funcs;
}

#undef X

gas_gl_program gas_gl_create_program(const size_t num_shaders, gas_gl_shader* shaders, gas_gl_program_funcs* funcs) {
    gas_gl_program program = { .funcs = funcs };
    program.id = funcs->glCreateProgram();

    for (size_t i = 0; i < num_shaders; i++) {
        funcs->glAttachShader(program.id, shaders[i].id);
        gas_gl_delete_shader(&shaders[i]);
    }

    funcs->glLinkProgram(program.id);

    int success;
    funcs->glGetProgramiv(program.id, GL_LINK_STATUS, &success);
    if (!success) {
        char log[512];
        funcs->glGetProgramInfoLog(program.id, 512, NULL, log);
        fputs(log, stderr);

        gas_gl_delete_program(&program);
        return program;
    }

    return program;
}

void gas_gl_delete_program(gas_gl_program* program) {
    program->funcs->glDeleteProgram(program->id);
}

void gas_gl_use_program(gas_gl_program* program) {
    program->funcs->glUseProgram(program->id);
}
