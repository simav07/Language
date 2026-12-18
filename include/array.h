#ifndef ARRAY_H
#define ARRAY_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static inline void * Resize(void * data, size_t size, size_t * capacity,
                            size_t elem_size, size_t initial_capacity) {

    if (!capacity || !elem_size || size > *capacity || (size && !data)) return NULL;

    size_t max_capacity = SIZE_MAX / elem_size;
    if (*capacity > max_capacity / 2) return NULL;

    size_t new_capacity = *capacity ? *capacity * 2 : initial_capacity;
    if (!new_capacity || new_capacity > max_capacity) return NULL;

    void * new_data = calloc(new_capacity, elem_size);
    if (!new_data) return NULL;

    if (size) memcpy(new_data, data, size * elem_size);
    free(data);
    *capacity = new_capacity;

    return new_data;
}

#endif
