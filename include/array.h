#ifndef ARRAY_H
#define ARRAY_H

#include <stdint.h>
#include <stdlib.h>

static void * ArrayResize(void * data, size_t size, size_t * capacity,
                     size_t elem_size, size_t initial_capacity) {

    if (!capacity || elem_size == 0) return NULL;
    if (size > *capacity) return NULL;
    if (size != 0 && !data) return NULL;

    const size_t max_capacity = SIZE_MAX / elem_size;
    size_t new_capacity = initial_capacity;

    if (*capacity != 0) {
        if (*capacity > max_capacity / 2) return NULL;
        new_capacity = *capacity * 2;
    }

    if (new_capacity == 0 || new_capacity > max_capacity) return NULL;

    void * new_data = realloc(data, new_capacity * elem_size);
    if (!new_data) return NULL;

    *capacity = new_capacity;

    return new_data;
}

#endif
