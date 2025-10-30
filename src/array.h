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

// Adds a value to the array but does not return the new array.
#define arr_push(array, value)         \
    {                                  \
        array = arr_add(array, value); \
    }

#define arr_get(type, array, index) ({        \
    Array _array = (array);                   \
    size_t _index = (index); /* check type */ \
    if (_index < 0 || _array.size <= _index)  \
        abort();                              \
    ((type*)(_array.data))[_index];           \
})
