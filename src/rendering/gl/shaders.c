#include "../../../include/rendering/gl/shaders.h"

#define X(type, name) funcs.name = (type)eglGetProcAddress(#name);

gas_gl_shader_funcs gas_gl_discover_shader_funcs() {
    gas_gl_shader_funcs funcs = {0};

    _GAS_GL_SHADER_FUNC_LIST(X)

    return funcs;
}

#undef X

static char* load_source(const char* path) {
    FILE* file = fopen(path, "r");
    if (!file) {
        perror("fopen");
        return NULL;
    }

    fseek(file, 0, SEEK_END);
    long long size = ftell(file);
    fseek(file, 0, SEEK_SET);

    char* buf = (char*)malloc(size + 1);
    fread(buf, 1, size, file);
    buf[size] = '\0';

    fclose(file);

    return buf;
}

static GLuint compile_shader(const char* source, const GLenum type, gas_gl_shader_funcs* funcs) {
    GLuint shader = funcs->glCreateShader(type);

    funcs->glShaderSource(shader, 1, &source, NULL);

    funcs->glCompileShader(shader);

    int success;
    funcs->glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[512];
        funcs->glGetShaderInfoLog(shader, 512, NULL, log);
        fputs(log, stderr);

        funcs->glDeleteShader(shader);
        return 0;
    }

    return shader;
}

gas_gl_shader gas_gl_load_shader(const char* path, const GLenum type, gas_gl_shader_funcs* funcs) {
    char* source = load_source(path);
    GLuint id = compile_shader(source, type, funcs);
    free(source);

    gas_gl_shader shader = { .id = id, .type = type, .funcs = funcs };
    return shader;
}

void gas_gl_delete_shader(gas_gl_shader* shader) {
    shader->funcs->glDeleteShader(shader->id);
}
