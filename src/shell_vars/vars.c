#include "../../include/shell_vars/vars.h"

IMPL_HASHMAP(gas_shell_vars, gas_shell_var)

void gas_shell_export_var(gas_shell_vars* vars, char* name) {
    gas_shell_var* var = gas_shell_vars_get(vars, name);

    var->exported = true;
}

void gas_shell_unset_var(gas_shell_vars* vars, char* name) {
    gas_shell_var var = {0};

    gas_shell_vars_set(vars, name, &var);
}

void gas_shell_read_env(gas_shell_vars* vars) {
    for (char** env = environ; *env != NULL; env++) {
	char* equals = strchr(*env, '=');
	if (!equals) continue;

	gas_shell_var var = { .val = equals + 1, .exported = true };

	char* key = (char*)malloc((equals - *env) + 1);
	strncpy(key, *env, equals - *env);
	key[equals - *env] = '\0';

	gas_shell_vars_set(vars, key, &var);

	free(key);
    }
}

gas_shell_env gas_shell_get_env(gas_shell_vars* vars) {
    char** env = (char**)malloc(sizeof(char*) * vars->count);
    size_t idx = 0;
    gas_shell_vars_entry* entry = NULL;

    for (size_t i = 0; i < vars->cap; i++) {
	entry = &vars->buckets[i];

	while (entry && entry->key) {
	    size_t len = strlen(entry->key) + strlen(entry->value.val) + 2;
	    env[idx] = (char*)malloc(len);
	    memset(env[idx], 0, len);

	    sprintf(env[idx++], "%s=%s", entry->key, entry->value.val);

	    entry = entry->next;
	}
    }

    gas_shell_env ret = { .env = env, .count = idx };

    return ret;
}

void gas_shell_delete_env(gas_shell_env* env) {
    for (size_t i = 0; i < env->count; i++) {
	free(env->env[i]);
    }
    free(env->env);
}
