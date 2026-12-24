#ifndef _GAS_INCLUDE_PARSERS_SHELL_COMMANDS_COMMANDS_H
#define _GAS_INCLUDE_PARSERS_SHELL_COMMANDS_COMMANDS_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/wait.h>
#include "../../shell_vars/vars.h"

typedef enum gas_shell_token_type {
    GAS_SHELL_WORD_TOKEN,

    GAS_SHELL_PIPE_TOKEN,
    GAS_SHELL_SEMICOLON_TOKEN,
    GAS_SHELL_AND_TOKEN,
    GAS_SHELL_OR_TOKEN,

    GAS_SHELL_INPUT_TOKEN,
    GAS_SHELL_OUTPUT_TOKEN,
    GAS_SHELL_APPEND_TOKEN,

    GAS_SHELL_EOF_TOKEN
} gas_shell_token_type;

typedef struct gas_shell_token {
    gas_shell_token_type type;
    char* data;

    struct gas_shell_token* next;
} gas_shell_token;

gas_shell_token* gas_shell_tokenize(char* str);

void gas_shell_delete_token(gas_shell_token* token);

typedef enum gas_shell_node_type {
    GAS_SHELL_COMMAND_NODE,
    GAS_SHELL_PIPELINE_NODE,
    GAS_SHELL_SEQUENCE_NODE,
    GAS_SHELL_AND_NODE,
    GAS_SHELL_OR_NODE,
} gas_shell_node_type;

typedef enum gas_shell_redirect_type {
    GAS_SHELL_INPUT_REDIRECT,
    GAS_SHELL_OUTPUT_REDIRECT,
    GAS_SHELL_APPEND_REDIRECT,
} gas_shell_redirect_type;

typedef struct gas_shell_redirect {
    gas_shell_redirect_type type;
    char* filename;
    struct gas_shell_redirect* next;
} gas_shell_redirect;

typedef struct gas_shell_ast_node {
    gas_shell_node_type type;

    struct gas_shell_ast_node* parent;

    union {
	struct {
	    char** argv;
	    int argc;
	    gas_shell_redirect* redirect;
	} command;

	// used for pipeline and sequences
	struct {
	    struct gas_shell_ast_node* left;
	    struct gas_shell_ast_node* right;
	} binary;
    };
} gas_shell_ast_node;

gas_shell_ast_node* gas_shell_parse_command(gas_shell_vars* vars, gas_shell_token* tok, gas_shell_token** out);

void gas_shell_free_ast(gas_shell_ast_node* ast);

int gas_shell_execute_ast(gas_shell_ast_node* ast, gas_shell_vars* vars);

#endif
