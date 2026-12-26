#ifndef _GAS_INCLUDE_PACKAGES_PACKAGES_H
#define _GAS_INCLUDE_PACKAGES_PACKAGES_H

#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define GAS_PACKAGES_PORTS "/usr/gas-pkgs"
#define GAS_PACKAGES_WORK "/tmp/gas-pkgs"
#define GAS_PACKAGES_DB "/var/lib/gas-pkgs"

#define _GAS_PACKAGES_DOWNLOAD_MODE_LIST(X) \
    X(CURL, curl) \
    X(GIT, git)

#define X(upper, lower) GAS_DOWNLOAD_##upper,
typedef enum gas_packages_download_mode {
    _GAS_PACKAGES_DOWNLOAD_MODE_LIST(X)
    GAS_PACKAGES_DOWNLOAD_MODE_COUNT
} gas_packages_download_mode;
#undef X

typedef struct gas_packages_pkg {
    char name[64];
    char version[32];
    char source[512];
    char depends[512];

    gas_packages_download_mode mode;
} gas_packages_pkg;

void gas_packages_edit_pkg(char* name);

gas_packages_pkg gas_packages_load_pkg(char* name);

void gas_packages_install(gas_packages_pkg* pkg);

void gas_packages_remove(char* name);

#endif
