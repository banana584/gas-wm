#include "../../include/files/files.h"

static char* strdup(const char* str) {
    char* s = (char*)malloc(strlen(str) + 1);
    memcpy(s, str, strlen(str));
    return s;
}

gas_files_file gas_files_open(char* filename, int flags) {
    gas_files_file file = { .filename = strdup(filename) };

    file.fd = open(filename, flags);

    return file;
}

void gas_files_write(gas_files_file* file, char* data) {
    size_t len = strlen(data);
    size_t written = 0;

    while (written < len) {
	written += (size_t)write(file->fd, data + written, len - written);
    }
}

char* gas_files_read(gas_files_file* file, size_t off, size_t len);

void gas_files_close(gas_files_file* file) {
    free(file->filename);
    close(file->fd);
}
