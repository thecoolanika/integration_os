#include "sys/mem/mem.h"

#include <stdio.h>
#include <stdlib.h>

int mem_init()
{
    FILE *cfg = fopen("config.cfg", "r");
    if (!cfg) {
        fprintf(stderr, "Could not read config.cfg. Make sure that you are running from the correct directory...\n");
        return -1;
    }

    long size = -1;
    char line[256];
    while (fgets(line, sizeof(line), cfg)) {
        long parsed;
        if (sscanf(line, "mem_size : %ld", &parsed) == 1) {
            size = parsed;
            break;
        }
    }

    if (fclose(cfg) == EOF) {
        fprintf(stderr, "Error closing config\n");
        return -1;
    }

    if (size <= 0) {
        fprintf(stderr, "Error reading memory size from config.cfg\n");
        return -1;
    }

    dram = malloc((size_t)size);
    if (!dram) {
        fprintf(stderr, "Could not allocate memory\n");
        return -1;
    }

    mem_size = size;
    return 0;
}
