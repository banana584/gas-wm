#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include "../include/parsers/shell_commands/commands.h"

#define _GAS_SHELL_MAX_LEN 1024

typedef struct gas_command gas_command;

typedef enum gas_connection_type {
    GAS_CONNECTION_AND,
    GAS_CONNECTION_OR,
    GAS_CONNECTION_PIPE,
} gas_connection_type;

typedef struct gas_connection {
    gas_connection_type type;
    gas_command* cmd;
} gas_connection;

typedef struct gas_command {
    char* path;
    char** args;
    size_t num_args;

    gas_connection next;
} gas_command;

char* copy_str(const char* str) {
    char* copy = (char*)malloc(strlen(str) + 1);
    memcpy(copy, str, strlen(str) + 1);
    return copy;
}

char* read_command() {
    char* buf = (char*)malloc(_GAS_SHELL_MAX_LEN + 1);

    fgets(buf, _GAS_SHELL_MAX_LEN + 1, stdin);
    buf[strcspn(buf, "\n")] = '\0';

    return buf;
}

int handle_token(gas_command* command, char* built, bool in_quotes) {
    if (in_quotes) return 1;

    if (!command->path) {
	command->path = copy_str(built);
    } else {
	command->args[command->num_args++] = copy_str(built);
    }

    return 0;
}

gas_command* parse_command(char* str, char* out) {
    gas_command* command = (gas_command*)malloc(sizeof(gas_command));
    memset(command, 0, sizeof(gas_command));

    bool in_quotes = false;
    char* built = (char*)malloc(_GAS_SHELL_MAX_LEN + 1);
    size_t built_len = 0;
    size_t max_args = 0;
    size_t path_len = 0;
    char* ptr = str;

    while (ptr < str + strlen(str)) {
	if (*ptr == ' ' && !in_quotes) {
	    if (path_len == 0) path_len = built_len;
	    max_args++;
	} else if (*ptr == '"' || *ptr == '\'') {
	    in_quotes = !in_quotes;
	}
	built_len++;
	ptr++;
    }

    ptr = str;
    built_len = 0;
    in_quotes = false;

    command->args = (char**)malloc(sizeof(char*) * max_args);

    while (ptr < str + strlen(str)) {
	switch (*ptr) {
	    case ' ':
		if (in_quotes) {
		    built[built_len++] = *ptr;
		    built[built_len] = '\0';
		    break;
		}

		if (strcmp(built, "&&") == 0) {
		    command->next.type = GAS_CONNECTION_AND;
		    command->next.cmd = parse_command(ptr, ptr);
		    break;
		} else if (strcmp(built, "||") == 0) {
		    command->next.type = GAS_CONNECTION_OR;
		    command->next.cmd = parse_command(ptr, ptr);
		    break;
		} else if (strcmp(built, "|") == 0) {
		    command->next.type = GAS_CONNECTION_PIPE;
		    command->next.cmd = parse_command(ptr, ptr);
		    break;
		}

		if (handle_token(command, built, in_quotes) == 1) break;

		memset(built, 0, _GAS_SHELL_MAX_LEN);
		built_len = 0;
		break;
	    case '"':
	    case '\'':
		in_quotes = !in_quotes;
    
		built[built_len++] = *ptr;
		built[built_len] = '\0';

		break;
	    default:
		built[built_len++] = *ptr;
		built[built_len] = '\0';
		break;
	}
	ptr++;
    }

    handle_token(command, built, in_quotes);

    free(built);

    if (out) {
	out = ptr;
    }

    return command;
}

int execute_single_command(gas_command* command) {
    pid_t pid = fork();

    if (pid == 0) {
	char* argv[command->num_args + 2];
	argv[0] = command->path;
	for (size_t i = 0; i < command->num_args; i++) {
	    argv[i + 1] = command->args[i];
	}
	argv[command->num_args + 1] = NULL;

	execv(command->path, argv);

	perror("execvp");
	exit(1);
    }

    int ret = 0;
    do {
	wait(&ret);
    } while (!WIFEXITED(ret));

    return WEXITSTATUS(ret);
}

/*
int execute_command(gas_command* command) {
    int ret = 0;
    gas_command* cur = command;

    while (cur) {
	ret = execute_single_command(cur);

	switch (cur->next.type) {
	    case GAS_CONNECTION_AND:
		int right_ret = execute_single_command(cur->next.cmd);
		

		break;
	    case GAS_CONNECTION_OR:
		break;
	    case GAS_CONNECTION_PIPE:
		break;
	}
    }

end:
    return;
}
*/

int main() {
    gas_shell_vars vars = gas_shell_vars_create();

    gas_shell_read_env(&vars);

    gas_shell_var* path = gas_shell_vars_get(&vars, "PATH");
    printf("PATH: %s\n", path->val);

    gas_shell_var var = { .val = "123", .exported = false };

    gas_shell_vars_set(&vars, "ABC", &var);

    char* buf = read_command();

    gas_shell_token* tokens = gas_shell_tokenize(buf);

    free(buf);

    gas_shell_ast_node* ast = gas_shell_parse_command(&vars, tokens, NULL);

    gas_shell_delete_token(tokens);

    gas_shell_execute_ast(ast, &vars);

    gas_shell_free_ast(ast);

    gas_shell_vars_destroy(&vars);

    return 0;
}
