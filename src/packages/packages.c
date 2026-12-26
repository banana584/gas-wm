#include "../../include/packages/packages.h"

#define X(upper, lower) #lower,
static char* download_modes[] = {
    _GAS_PACKAGES_DOWNLOAD_MODE_LIST(X)
};
#undef X

static char* copy_str(const char* s) {
    size_t len = strlen(s) + 1;
    char* str = (char*)malloc(len);
    memcpy(str, s, len);
    return str;
}

static int copy_file(char* from, char* to, mode_t mode) {
    int input = open(from, O_RDONLY);
    if (input < 0) return -1;

    unlink(to);
    int output = open(to, O_CREAT | O_WRONLY, mode);
    if (output < 0) {
	close(input);
	return -1;
    }

    char buf[64 * 1024];
    ssize_t count;

    while ((count = read(input, buf, sizeof(buf))) > 0) {
	if (write(output, buf, count) != count) {
	    count = -1;
	    break;
	}
    }
    fchmod(output, mode);
    close(input);
    close(output);

    return count < 0 ? -1 : 0;
}

static int copy_link(char* from, char* to) {
    char target[1024];
    ssize_t length = readlink(from, target, sizeof(target) - 1);
    if (length < 0) return -1;
    target[length] = '\0';

    unlink(to);
    return symlink(target, to);
}

static int install_tree(char* staging, char* path, FILE* manifest) {
    char dir_path[1024];
    snprintf(dir_path, sizeof(dir_path), "%s%s", staging, path);

    DIR* dir = opendir(dir_path);
    if (!dir) return -1;

    int result = 0;
    struct dirent* entry;
    while (result == 0 && (entry = readdir(dir))) {
	if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;

	char dest[1024];
	char from[2048];

	snprintf(dest, sizeof(dest), "%s/%s", path, entry->d_name);
	snprintf(from, sizeof(from), "%s%s", staging, dest);

	struct stat info;
	if (lstat(from, &info) < 0) {
	    result = -1;
	    break;
	}
	fprintf(manifest, "%s\n", dest);

	if (S_ISDIR(info.st_mode)) {
	    mkdir(dest, info.st_mode);
	    result = install_tree(staging, dest, manifest);
	} else if (S_ISLNK(info.st_mode)) {
	    result = copy_link(from, dest);
	} else {
	    result = copy_file(from, dest, info.st_mode);
	}

	if (result < 0) perror(dest);
    }
    closedir(dir);
    return result;
}

static int install_files(gas_packages_pkg* pkg) {
    char pkg_dir[256];
    char manifest_path[256];

    snprintf(pkg_dir, sizeof(pkg_dir), "%s/%s/pkg", GAS_PACKAGES_WORK, pkg->name);
    snprintf(manifest_path, sizeof(manifest_path), "%s/%s", GAS_PACKAGES_DB, pkg->name);

    mkdir(GAS_PACKAGES_DB, 0755);
    FILE* manifest = fopen(manifest_path, "w");
    if (!manifest) {
	perror(manifest_path);
	return -1;
    }

    int result = install_tree(pkg_dir, "", manifest);
    fclose(manifest);

    return result;
}

static int remove_package(char* name) {
    char manifest_path[256];

    snprintf(manifest_path, sizeof(manifest_path), "%s/%s", GAS_PACKAGES_DB, name);

    FILE* manifest = fopen(manifest_path, "r");
    if (!manifest) {
	perror(manifest_path);
	return -1;
    }

    static char* paths[1 << 16];
    ssize_t count = 0;
    char line[1024];

    while (count < (1 << 16) && fgets(line, sizeof(line), manifest)) {
	line[strcspn(line, "\n")] = '\0';
	paths[count++] = copy_str(line);
    }
    fclose(manifest);

    for (ssize_t i = count-1; i >= 0; i--) {
	remove(paths[i]);
	free(paths[i]);
    }

    unlink(manifest_path);
    return 0;
}

static void read_line(FILE* file, char* buf, size_t size) {
    buf[0] = '\0';
    if (fgets(buf, size, file)) {
	buf[strcspn(buf, "\n")] = '\0';
    }
}

static int pkg_load(char* name, gas_packages_pkg* pkg) {
    char command[1024];

    snprintf(
        command,
        sizeof(command),
        ". %s/%s/Pkgfile 2>/dev/null;"
        "echo \"$name\";"
        "echo \"$version\";"
        "echo \"${source[@]}\";"
        "echo \"${depends[@]}\";"
	"echo \"${mode}\";",
        GAS_PACKAGES_PORTS,
        name
    );

    FILE* pipe = popen(command, "r");
    if (!pipe) {
	return -1;
    }

    read_line(pipe, pkg->name, sizeof(pkg->name));
    read_line(pipe, pkg->version, sizeof(pkg->version));
    read_line(pipe, pkg->source, sizeof(pkg->source));
    read_line(pipe, pkg->depends, sizeof(pkg->depends));

    char mode_str[64];
    read_line(pipe, mode_str, sizeof(mode_str));

    for (size_t i = 0; i < GAS_PACKAGES_DOWNLOAD_MODE_COUNT; i++) {
	if (strcmp(mode_str, download_modes[i]) == 0) {
	    pkg->mode = (gas_packages_download_mode)i;
	    break;
	}
    }
    
    pclose(pipe);

    return pkg->name[0] == '\0' ? -1 : 0;
}

static int run(char* argv[], char* dir) {
    pid_t pid = fork();
    if (pid < 0) {
	return -1;
    } else if (pid == 0) {
	if (dir && chdir(dir) < 0) {
	    perror("dir");
	    _exit(127);
	}

	execvp(argv[0], argv);

	perror(argv[0]);
	_exit(127);
    }

    int status;
    waitpid(pid, &status, 0);

    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

static int fetch(char* url, char* dir, gas_packages_download_mode mode) {
    switch (mode) {
	case GAS_DOWNLOAD_CURL: ;
	    char* curl_argv[] = { "curl", "-fL", "-#", "-O", url, NULL };
	    return run(curl_argv, dir);
	
	case GAS_DOWNLOAD_GIT: ;
	    char* git_argv[] = { "git", "clone", url, NULL };
	    return run(git_argv, dir);
	
	default:
	    fprintf(stderr, "Invalid download mode\n");
	    return -1;
    }
}

static int build(gas_packages_pkg* pkg) {
    char work_dir[256];
    char src_dir[512];
    char pkg_dir[512];

    snprintf(work_dir, sizeof(work_dir), "%s/%s", GAS_PACKAGES_WORK, pkg->name);
    snprintf(src_dir, sizeof(src_dir), "%s/src", work_dir);
    snprintf(pkg_dir, sizeof(pkg_dir), "%s/pkg", work_dir);

    char* clean[] = {"rm", "-rf", work_dir, NULL };
    char* make_dirs[] = {"mkdir", "-p", src_dir, NULL };

    if (run(clean, NULL) != 0 || run(make_dirs, NULL) != 0) return -1;

    if (fetch(pkg->source, src_dir, pkg->mode) != 0) return -1;

    if (pkg->mode == GAS_DOWNLOAD_CURL) {
	char* tarball = strrchr(pkg->source, '/') + 1;

	char* extract[] = { "tar", "-xf", tarball, NULL };

	if (run(extract, src_dir) != 0) return -1;
    }

    char command[512];
    snprintf(command, sizeof(command), "set -e; . %s/%s/Pkgfile; build", GAS_PACKAGES_PORTS, pkg->name);
    setenv("SRC", src_dir, 1);
    setenv("PKG", pkg_dir, 1);
    char* script[] = { "sh", "-c", command, NULL };

    return run(script, src_dir);

    return 0;
}

void gas_packages_edit_pkg(char* name) {
    char* editor = getenv("EDITOR");
    if (!editor) {
	fprintf(stderr, "No editor in env\n");
	return;
    }

    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", GAS_PACKAGES_PORTS, name);

    mkdir(path, 0664);

    char file[1024];
    snprintf(file, sizeof(file) - strlen(path), "%s/Pkgfile", path);

    fclose(fopen(file, "a"));

    char* argv[] = { editor, file, NULL };
    run(argv, NULL);
}

gas_packages_pkg gas_packages_load_pkg(char* name) {
    gas_packages_pkg pkg;
    pkg_load(name, &pkg);
    return pkg;
}

void gas_packages_install(gas_packages_pkg* pkg) {
    char* rest = pkg->depends;
    char* depend;
    while ((depend = strtok_r(rest, " ", &rest))) {
	gas_packages_pkg depend_pkg = gas_packages_load_pkg(depend);
	gas_packages_install(&depend_pkg);
    }

    printf("Building %s %s\n", pkg->name, pkg->version);
    if (build(pkg) != 0) {
	fprintf(stderr, "%s: Build failed\n", pkg->name);
	return;
    }

    printf("Installing %s %s\n", pkg->name, pkg->version);
    if (install_files(pkg) != 0) {
	fprintf(stderr, "%s: Install failed\n", pkg->name);
    }
}

void gas_packages_remove(char* name) {
    remove_package(name);
}
