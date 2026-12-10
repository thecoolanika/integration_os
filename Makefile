CC = gcc
# context.c uses x86_64 inline asm; force that arch on Apple Silicon
ARCH =
UNAME_M := $(shell uname -m)
ifeq ($(UNAME_M),arm64)
ARCH = -arch x86_64
endif
FLAGS = $(ARCH) -Og -g -Wall -fcommon -fno-builtin
LIBFLAGS = -c
INCLUDE = -I. -Iinclude -Ihw3

DEVS = mem disk
UTILS = spinlock list string
ALLOCS = slaballocator buddyallocator
LIBS = proc kthread context sched
FS = mobj vnode namev svfs
ALL = $(DEVS) $(UTILS) $(ALLOCS) $(LIBS) $(FS)

DEVOBJS = bin/mem.o bin/disk.o
UTILOBJS = bin/spinlock.o bin/list.o bin/string.o
ALLOCOBJS = bin/slab_allocator.o bin/buddy_allocator.o
LIBOBJS = bin/proc.o bin/kthread.o bin/context.o bin/sched.o
FSOBJS = bin/mobj.o bin/vnode.o bin/namev.o bin/svfs.o
ALLOBJS = $(DEVOBJS) $(UTILOBJS) $(ALLOCOBJS) $(LIBOBJS) $(FSOBJS)

.PHONY: all clean boottest forktest shell_bin write_shell verify_shell $(ALL)

all: boottest forktest

shell_bin:
	$(MAKE) -C shell shell

write_shell: shell_bin $(ALL)
	$(CC) $(FLAGS) $(INCLUDE) $(ALLOBJS) test/write_shell_to_fs.c -o bin/write_shell_to_fs

verify_shell: $(ALL)
	$(CC) $(FLAGS) $(INCLUDE) $(ALLOBJS) test/verify_shell_on_fs.c -o bin/verify_shell_on_fs

mem:
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) sys/mem/mem.c -o bin/mem.o

disk:
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) sys/disk/disk.c -o bin/disk.o

spinlock:
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) util/spinlock.c -o bin/spinlock.o

list:
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) util/list.c -o bin/list.o

string:
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) util/string.c -o bin/string.o

slaballocator:
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) src/slab_allocator.c -o bin/slab_allocator.o

buddyallocator:
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) buddy_allocator.c -o bin/buddy_allocator.o

proc:
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) src/proc.c -o bin/proc.o

kthread:
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) src/kthread.c -o bin/kthread.o

context:
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) src/context.c -o bin/context.o

sched:
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) src/sched.c -o bin/sched.o

mobj:
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) hw3/mobj.c -o bin/mobj.o

vnode:
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) hw3/vnode.c -o bin/vnode.o

namev:
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) hw3/namev.c -o bin/namev.o

svfs:
	$(CC) $(FLAGS) $(LIBFLAGS) $(INCLUDE) hw3/svfs.c -o bin/svfs.o

boottest: $(ALL)
	$(CC) $(FLAGS) $(INCLUDE) $(ALLOBJS) test/boot_test.c -o bin/boot_test

forktest: $(ALL)
	$(CC) $(FLAGS) $(INCLUDE) $(ALLOBJS) test/fork_test.c -o bin/fork_test

clean:
	rm -rf bin/*
