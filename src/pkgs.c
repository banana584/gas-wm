#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "../include/packages/packages.h"

int main(int argc, char* argv[]) {
    if (argc < 3) {
	goto usage;
    }

    if (strcmp(argv[1], "edit") == 0) {
	for (int i = 2; i < argc; i++) {
	    gas_packages_edit_pkg(argv[i]);
	}
    } else if (strcmp(argv[1], "install") == 0) {
	for (int i = 2; i < argc; i++) {
	    gas_packages_pkg pkg = gas_packages_load_pkg(argv[2]);
	    gas_packages_install(&pkg);
	}
    } else if (strcmp(argv[1], "remove") == 0) {
	for (int i = 2; i < argc; i++) {
	    gas_packages_remove(argv[2]);
	}
    } else {
	goto usage;
    }

    return 0;

usage:
    fprintf(stderr, "%s: install|remove|edit <packages>\n", argv[0]);
    return -1;
}
