#include "memset.h"

void *memset(void *s, int c, unsigned n) {
    unsigned char *p = (unsigned char *)s;
    for (unsigned i = 0; i < n; i++) {
        p[i] = (unsigned char)c;
    }

    return s;
}
