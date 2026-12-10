#ifndef __SHELL_API_H__
#define __SHELL_API_H__

typedef struct shell_api {
    long (*read)(int fd, void *buf, unsigned long count);
    long (*write)(int fd, const void *buf, unsigned long count);
    long (*fork)(void);
    int (*execve)(const char *path, char *const argv[], char *const envp[]);
    long (*waitpid)(long pid, int *status, int options);
    void (*exit_child)(int status);
} shell_api_t;

#endif
