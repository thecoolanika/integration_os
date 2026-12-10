#include "kthread.h"
#include "proc.h"
#include "sched.h"
#include "buddy_allocator.h"
#include "svfs.h"
#include "vfs.h"
#include "mobj.h"
#include "pframe.h"
#include "shell_api.h"
#include "sys/disk/disk.h"
#include <assert.h>
#include <stdio.h>
#include <sys/mman.h>

#define SHELL_LOAD_ADDR 0x10000000UL

const int NUM_INITS = 6;

typedef void (*init_func_t)();
init_func_t init_funcs[] = {
    (init_func_t)mem_init,
    buddy_init, /* sets up slab bump ptr + buddy page allocator */
    proc_init,
    kthread_init,
    sched_init,
    proc_idleproc_init
};

static context_t bootstrap_ctx;
static int shell_ran;

extern long read(int fd, void *buf, unsigned long count);
extern long write(int fd, const void *buf, unsigned long count);
extern long fork(void);
extern int execve(const char *path, char *const argv[], char *const envp[]);
extern void _exit(int status);
extern long waitpid(long pid, int *status, int options);

static shell_api_t shell_api = {
    .read = read,
    .write = write,
    .fork = fork,
    .execve = execve,
    .waitpid = waitpid,
    .exit_child = _exit,
};

static void *initproc_run(long arg1, void *arg2) {
    (void)arg1;
    (void)arg2;

    /* 1. Initialize the fs */
    svfs_init();
    if (vfs_root_fs.fs_root == NULL) {
        return NULL;
    }

    /* 2. Look up /shell with namev */
    vnode_t *shell_vn = NULL;
    if (namev_open(vfs_root_fs.fs_root, "/shell", &shell_vn) != 0 ||
        shell_vn == NULL) {
        return NULL;
    }

    long size = shell_vn->vn_len;
    if (size <= 0) {
        return NULL;
    }

    /* 3. Allocate a buffer for the file */
    long npages = (size + PAGE_SIZE - 1) / PAGE_SIZE;
    char *buf = page_alloc_n((int)npages);
    if (buf == NULL) {
        return NULL;
    }

    /* 4. Fault in pframes, then read the file into the buffer */
    for (long i = 0; i < npages; i++) {
        pframe_t *pf = NULL;
        mobj_get_pframe(&shell_vn->vn_mobj, i, &pf);
        if (pf == NULL) {
            return NULL;
        }
    }

    long nread = shell_vn->vn_ops->read(shell_vn, 0, buf, size);
    if (nread != size) {
        return NULL;
    }

    size_t mapped_size = (size_t)npages * PAGE_SIZE;
    char *image = mmap((void *)SHELL_LOAD_ADDR, mapped_size,
                       PROT_READ | PROT_WRITE | PROT_EXEC,
                       MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    if (image == MAP_FAILED) {
        return NULL;
    }
    for (long i = 0; i < size; i++) {
        image[i] = buf[i];
    }
    page_free_n(buf, (int)npages);

    /* main is the first function in the flat image. */
    proc_t *shell_proc = proc_create("shell");
    if (shell_proc == NULL) {
        return NULL;
    }

    kthread_func_t shell_main = (kthread_func_t)image;
    kthread_t *shell_thr = kthread_create(shell_proc, shell_main, 0, &shell_api);
    if (shell_thr == NULL) {
        return NULL;
    }
    shell_ran = 1;

    while (shell_proc->p_state != PROC_DEAD) {
        sched_switch();
    }
    munmap(image, mapped_size);

    return NULL;
}

void *start_initproc(long arg1, void *arg2) {
    (void)arg1;
    (void)arg2;

    proc_initproc = proc_create("init");
    kthread_t *init_thread = kthread_create(proc_initproc, initproc_run, 0, NULL);

    // don't worry about using the scheduling system...
    curproc = proc_initproc;
    curthr = init_thread;

    context_make_active(&init_thread->kt_ctx);

    return NULL;
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

    // initialize subsystems
    for (int i = 0; i < NUM_INITS; i++) {
        init_funcs[i]();
    }
    disk_init();

    void *bootstrap_stack = page_alloc_n(1);
    if (bootstrap_stack == NULL) {
        fprintf(stderr, "boot_test: page_alloc_n(1) failed (buddy has no free memory?)\n");
        return -1;
    }

    context_setup(&bootstrap_ctx, start_initproc, 0, NULL, bootstrap_stack, PAGE_SIZE, NULL);
    context_switch(&bios_ctx, &bootstrap_ctx);

    // Test 1: initproc runs to completion and is marked dead
    assert(proc_initproc != NULL);
    assert(proc_initproc->p_state == PROC_DEAD);
    assert(shell_ran);
    printf("PASS: proc_initproc is PROC_DEAD after finishing\n");
    printf("PASS: loaded and executed /shell\n");

    // Test 2: idleproc is the parent of initproc
    assert(proc_initproc->p_pproc == &idleproc);
    assert(idleproc.p_state == PROC_RUNNING);
    printf("PASS: idleproc is initproc's parent and is still running\n");

    // Test 3: proc_initproc should have a distinct, nonzero pid from idleproc
    assert(proc_initproc->p_pid != idleproc.p_pid);
    printf("PASS: proc_initproc has a distinct pid from idleproc\n");

    // Test 4: idleproc's children list should contain proc_initproc's link
    assert(idleproc.p_children.size >= 1);
    printf("PASS: idleproc.p_children is non-empty after initproc was created\n");

    // Test 5: after proc_cleanup, initproc's p_children should be empty
    assert(proc_initproc->p_children.size == 0);
    printf("PASS: proc_initproc has no children\n");

    // Test 6: many proc alloc/free cycles must not leak buddy memory
    {
        const int N = 64;
        curproc = &idleproc;
        long before = buddy_free_bytes();
        for (int i = 0; i < N; i++) {
            proc_t *p = proc_create("leakcheck");
            assert(p != NULL);
            spinlock_lock(&idleproc.p_children_lock);
            list_remove_link(&idleproc.p_children, &p->p_child_link);
            spinlock_unlock(&idleproc.p_children_lock);
            proc_destroy(p);
        }
        long after = buddy_free_bytes();
        assert(after == before);
        printf("PASS: %d proc alloc/free cycles left buddy free bytes unchanged (%ld)\n",
               N, after);
    }

    return 0;
}
