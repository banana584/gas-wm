#include "../../../include/parsers/shell_commands/commands.h"

static bool is_operator(char c) {
    return c == '|' ||
	   c == '&' ||
	   c == '<' ||
	   c == '>' ||
	   c == ';';
}

static gas_shell_token* read_operator(char* str, int* i, gas_shell_token* tok) {
    switch (str[*i]) {
	case '|':
	    if (str[*i + 1] == '|') {
		*i += 1;
		tok->type = GAS_SHELL_OR_TOKEN;
	    } else {
		tok->type = GAS_SHELL_PIPE_TOKEN;
	    }
	    break;
	case '&':
	    if (str[*i + 1] == '&') {
		*i += 1;
		tok->type = GAS_SHELL_AND_TOKEN;
	    }
	    break;
	case '<':
	    tok->type = GAS_SHELL_INPUT_TOKEN;
	    break;
	case '>':
	    if (str[*i + 1] == '>') {
		*i += 1;
		tok->type = GAS_SHELL_APPEND_TOKEN;
	    } else {
		tok->type = GAS_SHELL_OUTPUT_TOKEN;
	    }
	    break;
	case ';':
	    tok->type = GAS_SHELL_SEMICOLON_TOKEN;
	    break;
    }

    *i += 1;

    gas_shell_token* new = (gas_shell_token*)malloc(sizeof(gas_shell_token));
    memset(new, 0, sizeof(gas_shell_token));

    tok->next = new;

    return new;
}

static gas_shell_token* read_word(char* str, int* i, gas_shell_token* tok) {
    char* buf = (char*)malloc(strlen(str) - *i + 1);
    memset(buf, 0, strlen(str) - *i + 1);
    size_t buf_len = 0;

    int quotes = 0; // 0 = none, 1 = single, 2 = double
    
    tok->type = GAS_SHELL_WORD_TOKEN;

    while (str[*i] != '\0') {
	if (isspace(str[*i]) && quotes == 0) break;


	if (quotes == 0) {
	    if (str[*i] == '\'') {
		quotes = 1;
	    } else if (str[*i] == '"') {
		quotes = 2;
	    } else {
		buf[buf_len++] = str[*i];
	    }
	} else if (quotes == 1) {
	    if (str[*i] == '\'') {
		quotes = 0;
	    } else {
		buf[buf_len++] = str[*i];
	    }
	} else if (quotes == 2) {
	    if (str[*i] == '"') {
		quotes = 0;
	    } else {
		buf[buf_len++] = str[*i];
	    }
	}

	*i += 1;
    }

    buf[buf_len] = '\0';

    buf = realloc(buf, buf_len + 1);
    tok->data = buf;

    gas_shell_token* new = (gas_shell_token*)malloc(sizeof(gas_shell_token));
    memset(new, 0, sizeof(gas_shell_token));

    tok->next = new;

    return new;
}

gas_shell_token* gas_shell_tokenize(char* str) {
    gas_shell_token* token = (gas_shell_token*)malloc(sizeof(gas_shell_token));
    gas_shell_token* first = token;
    memset(token, 0, sizeof(gas_shell_token));

    int i = 0;

    while (str[i] != '\0') {
	if (isspace(str[i])) {
	    i++;
	    continue;
	}

	if (is_operator(str[i])) {
	    token = read_operator(str, &i, token);
	    continue;
	}

	token = read_word(str, &i, token);
    }

    token->type = GAS_SHELL_EOF_TOKEN;

    return first;
}

void gas_shell_delete_token(gas_shell_token* token) {
    gas_shell_token* cur = token;

    while (cur) {
	gas_shell_token* tmp = cur->next;

	if (cur->data) free(cur->data);
	free(cur);

	cur = tmp;
    }
}

static char* copy_str(const char* s) {
    char* str = (char*)malloc(strlen(s) + 1);
    strcpy(str, s);
    return str;
}

static bool is_redirect(gas_shell_token_type type) {
    return type == GAS_SHELL_INPUT_TOKEN ||
	   type == GAS_SHELL_OUTPUT_TOKEN ||
	   type == GAS_SHELL_APPEND_TOKEN;
}

static char* expand_vars(gas_shell_vars* vars, const char* s) {
    size_t locs[64] = {0};
    size_t num_locs = 0;
    size_t idxs[64] = {0};

    char* unsets[64] = {0};
    size_t num_unsets = 0;

    memset(locs, -2, sizeof(size_t) * 64);
    memset(idxs, -2, sizeof(size_t) * 64);

    size_t init_len = strlen(s);
    
    char** keys = (char**)malloc(sizeof(char*) * vars->count);
    char** vals = (char**)malloc(sizeof(char*) * vars->count);
    size_t num_vals = 0;

    memset(keys, 0, sizeof(char*) * vars->count);
    memset(vals, 0, sizeof(char*) * vars->count);

    size_t len = 0;

    for (size_t i = 0; i < vars->cap; i++) {
	gas_shell_vars_entry* cur = &vars->buckets[i];

	do {
	    if (cur->key) {
		keys[num_vals] = cur->key;
		vals[num_vals++] = copy_str(cur->value.val);
	    }
	    cur = cur->next;
	} while (cur);
    }

    for (size_t i = 0; i < init_len; i++) {
	bool found = false;
	for (size_t j = 0; j < num_vals && !found; j++) {
	    if (*(s + i) == '$' && strncmp(s + i + 1, keys[j], strlen(keys[j])) == 0) {
		if ((strlen(s + i + 1) > strlen(keys[j])) && *(s + i + 2) != ' ') break;
		locs[num_locs] = i;
		idxs[num_locs++] = j;

		len += strlen(vals[j]);

		i += strlen(vals[j]);

		found = true;
	    }
	}
	if (!found) {
	    if (*(s + i) == '$') {
		locs[num_locs] = -1;
		idxs[num_locs++] = num_unsets;

		char built[64] = {0};
		size_t built_len = 0;
		size_t off = i + 1;
		while ((s + off) < (s + strlen(s)) && *(s + off) != ' ') {
		    built[built_len++] = *(s + off++);
		}

		unsets[num_unsets++] = copy_str(built);
	    } else {
		len++;
	    }
	}
    }

    char* buf = (char*)malloc(len + 1);

    for (size_t i = 0; i < num_locs; i++) {
	if (locs[i] == (size_t)-1) continue;
	strcpy(buf + locs[i], vals[idxs[i]]);
    }

    size_t current_char = 0;
    size_t current_loc = 0;

    for (size_t i = 0; i < len; i++) {
	if (i == locs[current_loc]) {
	    i += strlen(vals[idxs[current_loc]]) - 1;
	    current_char += strlen(keys[idxs[current_loc++]]) + 1;
	    continue;
	} else if (locs[current_loc] == (size_t)-1) {
	    i += 0;
	    current_char += strlen(unsets[idxs[current_loc++]]) + 1;

	    if (s[current_char] == '\0') {
		buf[i] = '\0';
		break;
	    }
	}

	buf[i] = s[current_char++];
    }
    buf[len] = '\0';

    for (size_t i = 0; i < num_unsets; i++) {
	free(unsets[i]);
    }

    for (size_t i = 0; i < num_vals; i++) {
	free(vals[i]);
    }
    free(vals);
    free(keys);

    return buf;
}

gas_shell_ast_node* gas_shell_parse_command(gas_shell_vars* vars, gas_shell_token* tok, gas_shell_token** out) {
    gas_shell_ast_node* node = (gas_shell_ast_node*)malloc(sizeof(gas_shell_ast_node));
    memset(node, 0, sizeof(gas_shell_ast_node));

    gas_shell_token* cur = tok;
    
    switch (tok->type) {
	case GAS_SHELL_EOF_TOKEN:
	    free(node);
	    return NULL;

	    break;
	case GAS_SHELL_WORD_TOKEN:
	    node->type = GAS_SHELL_COMMAND_NODE;
	    
	    while (cur) {
		if (cur->type != GAS_SHELL_WORD_TOKEN) break;

		node->command.argc++;

		cur = cur->next;
	    }
	    node->command.argc++;

	    cur = tok;
	    node->command.argv = (char**)malloc(sizeof(char*) * node->command.argc);

	    for (int i = 0; i < node->command.argc - 1; i++) {
		node->command.argv[i] = expand_vars(vars, cur->data);
		cur = cur->next;
	    }
	    node->command.argv[node->command.argc - 1] = NULL;

	    if (!cur || !is_redirect(cur->type)) break;

	    gas_shell_redirect* redirect = (gas_shell_redirect*)malloc(sizeof(gas_shell_redirect));
	    gas_shell_redirect* prev = NULL;
	    node->command.redirect = redirect;

	    while (cur && is_redirect(cur->type)) {
		redirect->type = (gas_shell_redirect_type)(cur->type - GAS_SHELL_INPUT_TOKEN);
		cur = cur->next;
		redirect->filename = copy_str(cur->data);
		cur = cur->next;

		redirect->next = (gas_shell_redirect*)malloc(sizeof(gas_shell_redirect));
		prev = redirect;
		redirect = redirect->next;
	    }

	    prev->next = NULL;
	    free(redirect);

	    break;
	case GAS_SHELL_PIPE_TOKEN:
	    node->type = GAS_SHELL_PIPELINE_NODE;

	    cur = cur->next;
	    node->binary.right = gas_shell_parse_command(vars, cur, &cur);
	    node->binary.right->parent = node;

	    break;
	case GAS_SHELL_SEMICOLON_TOKEN:
	    node->type = GAS_SHELL_SEQUENCE_NODE;

	    cur = cur->next;
	    node->binary.right = gas_shell_parse_command(vars, cur, &cur);
	    node->binary.right->parent = node;

	    break;
	case GAS_SHELL_AND_TOKEN:
	    node->type = GAS_SHELL_AND_NODE;

	    cur = cur->next;
	    node->binary.right = gas_shell_parse_command(vars, cur, &cur);
	    node->binary.right->parent = node;

	    break;
	case GAS_SHELL_OR_TOKEN:
	    node->type = GAS_SHELL_OR_NODE;

	    cur = cur->next;
	    node->binary.right = gas_shell_parse_command(vars, cur, &cur);
	    node->binary.right->parent = node;

	    break;
	default: break;
    }

    if (out) *out = cur;

    if (!cur || !cur->next) return node;

    gas_shell_ast_node* new = gas_shell_parse_command(vars, cur, &cur);

    switch (new->type) {
	case GAS_SHELL_PIPELINE_NODE:
	case GAS_SHELL_SEQUENCE_NODE:
	case GAS_SHELL_AND_NODE:
	case GAS_SHELL_OR_NODE:
	    new->binary.left = node;
	    node->parent = new;
	    break;
	default:
	    fprintf(stderr, "Invalid expression\n");
    }

    node->parent = new;

    return new;
}

void gas_shell_free_ast(gas_shell_ast_node* ast) {
    switch (ast->type) {
	case GAS_SHELL_COMMAND_NODE:
	    for (int i = 0; i < ast->command.argc; i++) {
		free(ast->command.argv[i]);
	    }
	    free(ast->command.argv);

	    gas_shell_redirect* cur = ast->command.redirect;
	    while (cur) {
		gas_shell_redirect* tmp = cur->next;

		free(cur->filename);
		free(cur);

		cur = tmp;
	    }

	    break;
	case GAS_SHELL_PIPELINE_NODE:
	case GAS_SHELL_SEQUENCE_NODE:
	case GAS_SHELL_AND_NODE:
	case GAS_SHELL_OR_NODE:
	    gas_shell_free_ast(ast->binary.left);
	    gas_shell_free_ast(ast->binary.right);

	    break;
    }

    free(ast);
}

static pid_t execute_command(gas_shell_ast_node* node, gas_shell_vars* vars, int pipeline /* 0 for none, 1 for left, 2 for right */, int pipefd[2]) {
    pid_t pid = fork();

    if (pid == 0) {
	if (pipeline == 0) {
	    gas_shell_redirect* cur = node->command.redirect;

	    while (cur) {
		int fd = 0;
		switch (cur->type) {
		    case GAS_SHELL_INPUT_REDIRECT:
			fd = open(cur->filename, O_RDONLY);
			dup2(fd, STDIN_FILENO);
			break;
		    case GAS_SHELL_OUTPUT_REDIRECT:
			fd = open(cur->filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);
			dup2(fd, STDOUT_FILENO);
			break;
		    case GAS_SHELL_APPEND_REDIRECT:
			fd = open(cur->filename, O_WRONLY | O_CREAT | O_APPEND, 0644);
			dup2(fd, STDOUT_FILENO);
			break;
		}
		close(fd);

		cur = cur->next;
	    }
	} else if (pipeline == 1) {
	    close(pipefd[0]);
	    dup2(pipefd[1], STDOUT_FILENO);
	    close(pipefd[1]);
	} else if (pipeline == 2) {
	    close(pipefd[1]);
	    dup2(pipefd[0], STDIN_FILENO);
	    close(pipefd[0]);
	}

	char* path = gas_shell_vars_get(vars, "PATH")->val;

	char* target = NULL;

	if (access(node->command.argv[0], F_OK | X_OK) == 0) {
	    target = copy_str(node->command.argv[0]);
	}

	if (!target) {
	    char* token = strtok(path, ":");
	    while (token) {
		target = (char*)malloc(strlen(token) + strlen(node->command.argv[0]) + 2);
		strcpy(target, token);
		strcat(target, "/");
		strcat(target, node->command.argv[0]);
		if (access(target, F_OK | X_OK) == 0) {
		    break;
		}
		free(target);

		token = strtok(NULL, ":");
	    }
	}

	node->command.argv[0] = target;

	gas_shell_env env = gas_shell_get_env(vars);

	execve(node->command.argv[0], node->command.argv, env.env);

	perror("execv");

	free(target);

	exit(1);
    }

    return pid;
}

int gas_shell_execute_ast(gas_shell_ast_node* ast, gas_shell_vars* vars) {
    int ret = 0;

    switch (ast->type) {
	case GAS_SHELL_COMMAND_NODE: ;
	    int pipefd[2] = {0};
	    int status = 0;

	    if (ast->parent && ast->parent->type == GAS_SHELL_PIPELINE_NODE) {
		pipe(pipefd);

		gas_shell_ast_node* left = ast->parent->binary.left;
		gas_shell_ast_node* right = ast->parent->binary.right;

		pid_t left_pid = execute_command(left, vars, 1, pipefd);
		pid_t right_pid = execute_command(right, vars, 2, pipefd);

		close(pipefd[0]);
		close(pipefd[1]);

		waitpid(left_pid, NULL, 0);
		waitpid(right_pid, &status, 0);
	    } else {
		pid_t pid = execute_command(ast, vars, 0, pipefd);

		waitpid(pid, &status, 0);
	    }

	    if (WIFEXITED(status)) {
		ret = WEXITSTATUS(status);
	    } else {
		ret = 128 + WTERMSIG(status);
	    }

	    break;
	case GAS_SHELL_PIPELINE_NODE:
	    gas_shell_execute_ast(ast->binary.left, vars);
	    ret = gas_shell_execute_ast(ast->binary.right, vars);

	    break;
	case GAS_SHELL_SEQUENCE_NODE:
	    gas_shell_execute_ast(ast->binary.left, vars);
	    ret = gas_shell_execute_ast(ast->binary.right, vars);

	    break;
	case GAS_SHELL_AND_NODE:
	    ret = gas_shell_execute_ast(ast->binary.left, vars);
	    if (ret == 0) ret = gas_shell_execute_ast(ast->binary.right, vars);

	    break;
	case GAS_SHELL_OR_NODE:
	    ret = gas_shell_execute_ast(ast->binary.left, vars);
	    if (ret != 0) ret = gas_shell_execute_ast(ast->binary.right, vars);

	    break;
    }

    return ret;
}
