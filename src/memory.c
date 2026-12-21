#include <stdio.h>
#include <stdlib.h>

#include "memory.h"

void* reallocate(void* pointer, size_t oldSize, size_t newSize) {
    if (newSize == 0) {
        free(pointer);
        return NULL;
    }

    if (oldSize == 0) {
        void* allocated_memory = malloc(newSize);
        if (allocated_memory == NULL) {
            perror("Out of memory");
            exit(1);
        }
        return allocated_memory;
    }

    if (newSize == oldSize) {
        return pointer;
    }

    void* allocated_memory = realloc(pointer, newSize);
    if (allocated_memory == NULL) {
        perror("Out of memory");
        exit(1);
    }

    return allocated_memory;
}
