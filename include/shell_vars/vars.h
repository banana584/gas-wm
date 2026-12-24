#ifndef _GAS_INCLUDE_SHELL_VARS_VARS_H
#define _GAS_INCLUDE_SHELL_VARS_VARS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include "../data_structures/hashmap.h"

extern char** environ;

typedef struct gas_shell_var {
    char* val;
    bool exported;
} gas_shell_var;

typedef struct gas_shell_env {
    char** env;
    size_t count;
} gas_shell_env;

DECLARE_HASHMAP(gas_shell_vars, gas_shell_var)

void gas_shell_export_var(gas_shell_vars* vars, char* name);

void gas_shell_unset_var(gas_shell_vars* vars, char* name);

void gas_shell_read_env(gas_shell_vars* vars);

gas_shell_env gas_shell_get_env(gas_shell_vars* vars);

void gas_shell_delete_env(gas_shell_env* env);

#endif
