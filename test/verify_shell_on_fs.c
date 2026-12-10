/*
 * Boot the FS, look up /shell via namev, read it back, and compare to the
 * original host binary.
 */
#include "buddy_allocator.h"
#include "svfs.h"
#include "vfs.h"

#include <stdio.h>
#include <string.h>

#define SHELL_MAX (1024 * 1024)
static char host_data[SHELL_MAX];
static char fs_data[SHELL_MAX];

int main(void) {
    const char *host_path = "shell/bin/shell";

    FILE *host = fopen(host_path, "rb");
    if (host == NULL) {
        fprintf(stderr, "could not open %s\n", host_path);
        return 1;
    }
    long host_len = (long)fread(host_data, 1, SHELL_MAX, host);
    fclose(host);
    if (host_len <= 0 || host_len == SHELL_MAX) {
        fprintf(stderr, "could not read %s\n", host_path);
        return 1;
    }

    if (mem_init() != 0) {
        fprintf(stderr, "mem_init failed\n");
        return 1;
    }
    buddy_init();
    svfs_init();

    if (vfs_root_fs.fs_root == NULL) {
        fprintf(stderr, "svfs_init failed\n");
        return 1;
    }

    vnode_t *file = NULL;
    if (namev_open(vfs_root_fs.fs_root, "/shell", &file) != 0 || file == NULL) {
        fprintf(stderr, "could not open /shell\n");
        return 1;
    }

    if (file->vn_len != host_len) {
        fprintf(stderr, "/shell has wrong size\n");
        return 1;
    }

    long n = file->vn_ops->read(file, 0, fs_data, host_len);
    if (n != host_len ||
        memcmp(host_data, fs_data, (size_t)host_len) != 0) {
        fprintf(stderr, "/shell does not match %s\n", host_path);
        return 1;
    }

    printf("PASS: /shell matches %s (%ld bytes)\n", host_path, host_len);
    return 0;
}
