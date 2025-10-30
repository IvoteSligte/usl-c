#pragma once

#include <stddef.h>

typedef struct {
    size_t size;
    void* data;
} Array;

// Adds a value to the array and returns the new array.
// Assumes that ARRAY's element type is typeof(VALUE).
#define arr_add(array, value) ({                                    \
    typeof(value)* data = malloc(sizeof(value) * (array.size + 1)); \
    if (data == NULL)                                               \
        abort();                                                    \
    data[array.size] = value;                                       \
    (Array) { .size = array.size + 1, .data = data };               \
})
