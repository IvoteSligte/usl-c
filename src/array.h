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
#define arr_add(array, value) ({                                                   \
    Array _array = (array);                                                        \
    printf("ARRAY SIZE(%zu)\n", _array.size);                                      \
    typeof(value)* data = realloc(_array.data, sizeof(value) * (_array.size + 1)); \
    if (data == NULL) {                                                            \
        fprintf(stderr, "realloc failed in arr_add\n");                            \
        fflush(stderr);                                                            \
        abort();                                                                   \
    }                                                                              \
    data[_array.size] = value;                                                     \
    (Array) { .size = _array.size + 1, .data = data }; /* Value returned. */       \
})

// Adds a value to the array but does not return the new array.
#define arr_push(array, value)                                                           \
    {                                                                                    \
        Array* _array = (array);                                                         \
        typeof(value)* data = realloc(_array->data, sizeof(value) * (_array->size + 1)); \
        if (data == NULL) {                                                              \
            fprintf(stderr, "realloc failed in arr_push\n");                             \
            fflush(stderr);                                                              \
            abort();                                                                     \
        }                                                                                \
        data[_array->size] = value;                                                      \
        _array->size += 1;                                                               \
        _array->data = data;                                                             \
    }

#define arr_get(type, array, index) ({                                       \
    Array _array = (array);                                                  \
    size_t _index = (index); /* check type */                                \
    if (_index >= _array.size) {                                             \
        fprintf(                                                             \
            stderr,                                                          \
            "%s:%i arr_get index %zu out of bounds for array of size %zu\n", \
            __FILE__,                                                        \
            __LINE__,                                                        \
            _index,                                                          \
            _array.size);                                                    \
        fflush(stderr);                                                      \
        abort();                                                             \
    }                                                                        \
    ((type*)(_array.data))[_index]; /* Value returned. */                    \
})

#define arr_free(type, array, callback)            \
    {                                              \
        Array _array = (array);                    \
        for (size_t i = 0; i < _array.size; i++) { \
            type value = arr_get(type, array, i);  \
            (callback)(&value);                    \
        }                                          \
        free(_array.data);                         \
    }
