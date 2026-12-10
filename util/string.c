#include "util/string.h"

#include <stddef.h> // for NULL


int strlen(const char *str) {
    if (str == NULL) {
        return 0;
    }
    int length = 0;
    // loop until the end of the string
    while (str[length] != '\0') {
	    ++length;
    }
    return length;
}

void strncpy(char *dest, const char *src, long len) {
    for (size_t a = 0; a < len; a ++) {
        dest[a] = src[a];
    }
}