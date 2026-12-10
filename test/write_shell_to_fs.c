/*
 * Copy the host shell binary into the simulated FS as /shell
 * (same idea as HW3 test1_host_to_fs).
 *
 * For later proc_shell_start (Linux musl-static non-PIE x86_64):
 *   re-check with: readelf -Ws shell/bin/shell | grep -E 'main|_start'
 */
#include "buddy_allocator.h"
#include "svfs.h"
#include "vfs.h"

#include <stdio.h>
#define SHELL_MAX (1024 * 1024)
static char shell_buf[SHELL_MAX];

int main(void) {
    const char *host_path = "shell/bin/shell";

    if (mem_init() != 0) {
        fprintf(stderr, "mem_init failed\n");
        return 1;
    }
    buddy_init();
    svfs_init();

    vnode_t *root = vfs_root_fs.fs_root;
    if (root == NULL) {
        fprintf(stderr, "svfs_init failed\n");
        return 1;
    }

    FILE *host = fopen(host_path, "rb");
    if (host == NULL) {
        fprintf(stderr, "could not open %s\n", host_path);
        return 1;
    }
    long len = (long)fread(shell_buf, 1, SHELL_MAX, host);
    fclose(host);

    if (len <= 0 || len == SHELL_MAX) {
        fprintf(stderr, "could not read %s\n", host_path);
        return 1;
    }

    vnode_t *file = NULL;
    if (root->vn_ops->lookup(root, "shell", 5, &file) != 0 &&
        root->vn_ops->mknod(root, "shell", 5, &file) != 0) {
        fprintf(stderr, "could not create /shell\n");
        return 1;
    }

    if (file == NULL || file->vn_ops->write(file, 0, shell_buf, len) != len) {
        fprintf(stderr, "could not write /shell\n");
        return 1;
    }

    mobj_flush(&file->vn_mobj);
    mobj_flush(&root->vn_mobj);
    printf("PASS: wrote %ld bytes to /shell\n", len);
    return 0;
}
