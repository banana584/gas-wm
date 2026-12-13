#ifndef _GAS_INCLUDE_FILES_FILES_H
#define _GAS_INCLUDE_FILES_FILES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <stdint.h>
#include <unistd.h>

typedef struct gas_files_file {
    char* filename;
    int fd;
} gas_files_file;

gas_files_file gas_files_open(char* filename, int flags);

void gas_files_write(gas_files_file* file, char* data);

char* gas_files_read(gas_files_file* file, size_t off, size_t len);

void gas_files_close(gas_files_file* file);

#endif
