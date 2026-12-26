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

/**
 * @def GAS_PACKAGES_PORTS
 * @brief The directory for the storage of Pkgfiles describing installs.
*/
#define GAS_PACKAGES_PORTS "/usr/gas-pkgs"
/**
 * @def GAS_PACKAGES_WORK
 * @brief The directory where sources are compiled.
*/
#define GAS_PACKAGES_WORK "/tmp/gas-pkgs"
/**
 * @def GAS_PACKAGES_DB
 * @brief The directory where the database for installed packages is stored.
*/
#define GAS_PACKAGES_DB "/var/lib/gas-pkgs"

#define _GAS_PACKAGES_DOWNLOAD_MODE_LIST(X) \
    X(CURL, curl) \
    X(GIT, git)

#define X(upper, lower) GAS_DOWNLOAD_##upper,

/**
 * @enum gas_packages_download_mode
 * @brief Describes a mode to download sources with.
*/
typedef enum gas_packages_download_mode {
    _GAS_PACKAGES_DOWNLOAD_MODE_LIST(X)
    /**< The amount of modes in the enum. */
    GAS_PACKAGES_DOWNLOAD_MODE_COUNT
} gas_packages_download_mode;

#undef X

/**
 * @struct gas_packages_pkg
 * @brief Represents a package loaded from a Pkgfile.
*/
typedef struct gas_packages_pkg {
    /**< Name of the package from Pkgfile. */
    char name[64];
    /**< Version of the package from Pkgfile. */
    char version[32];
    /**< Source url of the package from Pkgfile. */
    char source[512];
    /**< Dependencies of the package from Pkgfile. */
    char depends[512];

    /**< Mode to download source in from Pkgfile. */
    gas_packages_download_mode mode;
} gas_packages_pkg;

/**
 * @brief Launches an editor for a package, required root permission.
 *
 * Launches the editor stored in EDITOR environment variable and edits the Pkgfile associated with name. If the directory or file does not exist it will be created.
 *
 * @param[in] name The name of the package to edit.
*/
void gas_packages_edit_pkg(char* name);

/**
 * @brief Loads a package from a Pkgfile.
 *
 * @param[in] name The name of the package to load.
 * @return The loaded package struct.
*/
gas_packages_pkg gas_packages_load_pkg(char* name);

/**
 * @brief Installs a loaded package, requires root permission.
 *
 * @param[in] pkg The loaded package to download, build and install.
*/
void gas_packages_install(gas_packages_pkg* pkg);

/**
 * @brief Removes an installed package, requires root permission.
 *
 * @param[in] name The name of the package to remove.
*/
void gas_packages_remove(char* name);

#endif
