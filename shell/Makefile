# HW1 shell makefile
# Only compiles on the course VM, not macOS.
CC = gcc
LD = ld
OBJCOPY = objcopy
CFLAGS = -g -O0 -Iinclude -I. -fno-pie -fno-stack-protector
LDFLAGS = -no-pie -z execstack
INTEGRATION_CFLAGS = -O0 -ffreestanding -fno-pic -fno-pie \
	-fno-stack-protector -fno-asynchronous-unwind-tables -I../include

.PHONY: all shell host_shell clean

all: shell

string:
	mkdir -p bin
	$(CC) $(CFLAGS) util/string.c -o bin/string.o -c

memset:
	mkdir -p bin
	$(CC) $(CFLAGS) util/memset.c -o bin/memset.o -c

exec:
	mkdir -p bin
	$(CC) $(CFLAGS) src/exec.c -o bin/exec.o -c

input: string memset
	mkdir -p bin
	$(CC) $(CFLAGS) src/input.c -o bin/input.o -c

shell:
	mkdir -p bin
	$(CC) $(INTEGRATION_CFLAGS) -c test/integration_shell.c -o bin/integration_shell.o
	$(LD) -nostdlib -static -z execstack -Ttext=0x10000000 -e main \
		bin/integration_shell.o -o bin/shell.elf
	$(OBJCOPY) -O binary bin/shell.elf bin/shell

host_shell: exec input
	mkdir -p bin
	$(CC) $(CFLAGS) -c test/shell.c -o bin/shell_main.o
	$(CC) $(LDFLAGS) bin/string.o bin/memset.o bin/exec.o bin/input.o bin/shell_main.o -o bin/host_shell

clean:
	rm -rf bin/*
