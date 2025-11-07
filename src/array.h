#pragma once

#include "alloc.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// TODO: use defines per type instead of void* ?

typedef struct {
    size_t size;
    void* data;
} Array;

#define arr_empty ((Array) { .size = 0, .data = NULL })

// Creates an array containing a single element.
#define arr_one(value) ((Array) { .size = 1, .data = alloc(value) })

// Adds a value to the array and returns the new array.
// Assumes that ARRAY's element type is typeof(VALUE).
#define arr_add(array, value) ({                                                     \
    typeof(value)* data = realloc((array).data, sizeof(value) * ((array).size + 1)); \
    if (data == NULL) {                                                              \
        fprintf(stderr, "realloc failed in arr_add\n");                              \
        fflush(stderr);                                                              \
        abort();                                                                     \
    }                                                                                \
    data[(array).size] = value;                                                      \
    (Array) { .size = (array).size + 1, .data = data }; /* Value returned. */        \
})

// Adds a value to the array but does not return the new array.
#define arr_push(array, value)               \
    {                                        \
        *(array) = arr_add(*(array), value); \
    }

#define arr_get_ptr(type, array, index) ({                                       \
    size_t _index = (index); /* check type */                                    \
    if (_index >= (array).size) {                                                \
        fprintf(                                                                 \
            stderr,                                                              \
            "%s:%i arr_get_ptr index %zu out of bounds for array of size %zu\n", \
            __FILE__,                                                            \
            __LINE__,                                                            \
            _index,                                                              \
            (array).size);                                                       \
        fflush(stderr);                                                          \
        abort();                                                                 \
    }                                                                            \
    &((type*)((array).data))[_index]; /* Value returned. */                      \
})

#define arr_get(type, array, index) ({ \
    *arr_get_ptr(type, array, index);  \
})

// Applies CALLBACK to each element (with type TYPE) in ARRAY.
#define arr_foreach(type, state, array, callback)      \
    {                                                  \
        for (size_t i = 0; i < (array).size; i++) {    \
            type* value = arr_get_ptr(type, array, i); \
            (callback)(state, value);                  \
        }                                              \
    }

#define arr_free(type, array, callback)                \
    {                                                  \
        for (size_t i = 0; i < (array).size; i++) {    \
            type* value = arr_get_ptr(type, array, i); \
            (callback)(value);                         \
        }                                              \
        free((array).data);                            \
    }
