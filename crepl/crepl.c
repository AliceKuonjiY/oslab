#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <dlfcn.h>
#include <signal.h>
#include <dirent.h>
#include <sys/wait.h>

#include "log.h"

int compile_function(const char *name) {
    char src_file[256], lib_file[256];
    snprintf(src_file, sizeof(src_file), "%s.c", name);
    snprintf(lib_file, sizeof(src_file), "%s.so", name);

    char *argv[] = {
        "gcc",
        "-fPIC",
        "-shared",
        "-Wno-implicit-function-declaration",
        "-o",
        lib_file,
        src_file,
        NULL
    };

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        return -1;
    }

    if (pid == 0) {
        // child
        execvp("gcc", argv);
    } else {
        // parent
        waitpid(pid, NULL, 0);
    }

    return 0;
}

void *load_function(const char *name) {
    char lib_file[256];
    snprintf(lib_file, sizeof(lib_file), "%s.so", name);

    void *handle = dlopen(lib_file, RTLD_LAZY | RTLD_GLOBAL);
    if (handle == NULL) {
        fprintf(stderr, "%s\n", dlerror());
        return NULL;
    }
    dlerror();

    return handle;
}

// Compile a function definition and load it
bool compile_and_load_function(const char* function_def) {
    // create source file
    char temp_file[] = "/tmp/crepl_function_XXXXXX";
    int fd = mkstemp(temp_file);
    if (fd == -1) {
        perror("mkstemp");
        return false;
    }

    char newname[256];
    snprintf(newname, sizeof(newname), "%s.c", temp_file);

    log(DEBUG, "%s", newname);

    if (rename(temp_file, newname) == -1) {
        perror("rename failed");
        close(fd);
        unlink(temp_file);
        return false;
    }

    if (write(fd, function_def, strlen(function_def)) < 0) {
        perror("write");
        close(fd);
        unlink(newname);
        return false;
    }
    close(fd);

    if (compile_function(temp_file) < 0) {
        return false;
    }

    if (load_function(temp_file) == NULL) {
        return false;
    }

    unlink(newname);
    return true;
}

// Evaluate an expression
bool evaluate_expression(const char* expression, int* result) {
    // create source file
    char temp_file[] = "/tmp/crepl_expression_XXXXXX";
    int fd = mkstemp(temp_file);
    if (fd == -1) {
        perror("mkstemp");
        return false;
    }

    char newname[256];
    snprintf(newname, sizeof(newname), "%s.c", temp_file);

    log(DEBUG, "%s", newname);

    if (rename(temp_file, newname) == -1) {
        perror("rename failed");
        close(fd);
        unlink(temp_file);
        return false;
    }

    static int exp_cnt = 0;

    char exp_name[256];
    char warpper_function[1024];
    sprintf(exp_name, "__expr_wrapper_%d", ++exp_cnt);
    sprintf(warpper_function, "int %s() { int result = %s; return result; }", exp_name, expression);

    if (write(fd, warpper_function, strlen(warpper_function)) < 0) {
        perror("write");
        close(fd);
        unlink(newname);
        return false;
    }
    close(fd);

    if (compile_function(temp_file) < 0) {
        return false;
    }

    void *handle = load_function(temp_file);
    if (handle == NULL) {
        return false;
    }

    int (*eval)(void) = dlsym(handle, exp_name);
    if (eval == NULL) {
        perror("dlsym");
        return false;
    }
    *result = eval();

    dlclose(handle);
    unlink(newname);
    return true;
}

void main_loop() {
    int T = 100;
    while (T--) {
        char line[1024];
        printf("crepl> ");
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL
            || (strlen(line) == 1 && line[0] == '\n')) {
            continue;
        }

        if (strcmp(line, "exit()\n") == 0) {
            break;
        }

        if (strlen(line) >= 3 && strncmp(line, "int", 3) == 0) {
            if (!compile_and_load_function(line)) {
                printf("\033[31mComplite Error!\033[0m\n");
                fflush(stdout);
            } else {
                printf("\033[32mAdded\033[0m: %s", line);
                fflush(stdout);
            }
        } else {
            int result;
            if (!evaluate_expression(line, &result)) {
                printf("\033[31mInvalid expression!\033[0m\n");
                fflush(stdout);
            } else {
                printf("\033[32mResult\033[0m: %d\n", result);
                fflush(stdout);
            }
        }
    }
}

static void handler(int signum) {
    struct dirent *entry;
    DIR *dir = opendir("/tmp");

    if (dir == NULL) {
        perror("opendir");
        return;
    }

    while ((entry = readdir(dir)) != NULL) {
        if (strncmp(entry->d_name, "crepl", 5) == 0) {
            char filepath[PATH_MAX];
            snprintf(filepath, sizeof(filepath), "/tmp/%s", entry->d_name);
            if (unlink(filepath) == -1) {
                perror("unlink");
            }
        }
    }

    closedir(dir);
    exit(EXIT_SUCCESS);
}

int main() {
    signal(SIGINT, handler);
    main_loop();
    handler(0);
    return 0;
}
