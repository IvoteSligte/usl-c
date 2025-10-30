#pragma once

#include "alloc.h"
#include <stddef.h>
#include <stdlib.h>

typedef struct {
    size_t size;
    void* data;
} Array;

// Creates an array containing a single element.
#define arr_one(value) ((Array) { .size = 1, .data = alloc(value) })

// Adds a value to the array and returns the new array.
// Assumes that ARRAY's element type is typeof(VALUE).
#define arr_add(array, value) ({                                                 \
    typeof(value)* data = realloc(array.data, sizeof(value) * (array.size + 1)); \
    if (data == NULL)                                                            \
        abort();                                                                 \
    data[array.size] = value;                                                    \
    (Array) { .size = array.size + 1, .data = data };                            \
})
