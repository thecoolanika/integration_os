#include "shell_api.h"

#define STDIN  0
#define STDOUT 1
#define STDERR 2

#define COMMAND_SIZE 256
#define MAX_ARGS 32

static long string_length(const char *text) {
    long length = 0;
    while (text[length] != '\0') {
        length++;
    }
    return length;
}

static int string_equal(const char *left, const char *right) {
    while (*left != '\0' && *left == *right) {
        left++;
        right++;
    }
    return *left == *right;
}

static void print(shell_api_t *api, int fd, const char *text) {
    api->write(fd, text, (unsigned long)string_length(text));
}

static int read_line(shell_api_t *api, char *line) {
    int length = 0;

    while (length < COMMAND_SIZE - 1) {
        char c;
        long result = api->read(STDIN, &c, 1);
        if (result <= 0) {
            return length != 0;
        }
        if (c == '\n' || c == '\r') {
            break;
        }
        line[length++] = c;
    }
    line[length] = '\0';
    return 1;
}

static int split_line(char *line, char **argv) {
    int argc = 0;
    int in_word = 0;

    for (int i = 0; line[i] != '\0'; i++) {
        if (line[i] == ' ' || line[i] == '\t') {
            line[i] = '\0';
            in_word = 0;
        } else if (!in_word) {
            if (argc == MAX_ARGS - 1) {
                break;
            }
            argv[argc++] = &line[i];
            in_word = 1;
        }
    }
    argv[argc] = 0;
    return argc;
}

static int make_path(char *path, const char *directory, const char *name) {
    int i = 0;
    int j = 0;

    while (directory[i] != '\0' && i < COMMAND_SIZE - 1) {
        path[i] = directory[i];
        i++;
    }
    while (name[j] != '\0' && i < COMMAND_SIZE - 1) {
        path[i++] = name[j++];
    }
    path[i] = '\0';
    return name[j] == '\0';
}

static void run_command(shell_api_t *api, char **argv) {
    long pid = api->fork();
    if (pid < 0) {
        print(api, STDERR, "fork failed\n");
        return;
    }

    if (pid == 0) {
        char *envp[] = { "PATH=/bin:/usr/bin", 0 };
        char path[COMMAND_SIZE];

        api->execve(argv[0], argv, envp);
        if (make_path(path, "/bin/", argv[0])) {
            api->execve(path, argv, envp);
        }
        if (make_path(path, "/usr/bin/", argv[0])) {
            api->execve(path, argv, envp);
        }
        print(api, STDERR, "command not found\n");
        api->exit_child(127);
        for (;;) {
        }
    }

    {
        int status;
        api->waitpid(pid, &status, 0);
    }
}

/*
 * The linker places this function at the first byte of the flat image.
 * arg2 is the callback table supplied by boot_test.
 */
__attribute__((section(".text.startup"), used))
void *main(long arg1, void *arg2) {
    shell_api_t *api = (shell_api_t *)arg2;
    (void)arg1;

    for (;;) {
        char line[COMMAND_SIZE];
        char *argv[MAX_ARGS];

        print(api, STDOUT, "> ");
        if (!read_line(api, line)) {
            break;
        }
        if (split_line(line, argv) == 0) {
            continue;
        }
        if (string_equal(argv[0], "exit")) {
            break;
        }
        run_command(api, argv);
    }
    return 0;
}
