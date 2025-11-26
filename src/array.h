#pragma once

#include "alloc.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// TODO: use defines per type instead of void* ?

// FIXME: currently the macros do not handle arrays well that are returned from functions with side-effects
//     for example: arr_get(int, get_int_array_and_print_stuff(), 0)
//     would run the function several times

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

// Adds a value to the array passed by pointer. Does not return the new array.
#define arr_push(array, value)               \
    {                                        \
        *(array) = arr_add(*(array), value); \
    }

// Adds a value to the front of the array and returns the new array.
#define arr_add_front(array, value) ({                                               \
    typeof(value)* data = realloc((array).data, sizeof(value) * ((array).size + 1)); \
    if (data == NULL) {                                                              \
        fprintf(stderr, "realloc failed in arr_preadd\n");                           \
        fflush(stderr);                                                              \
        abort();                                                                     \
    }                                                                                \
    memmove(data + 1, data, sizeof(value) * (array).size);                           \
    data[0] = value;                                                                 \
    (Array) { .size = (array).size + 1, .data = data }; /* Value returned. */        \
})

#define arr_push_front(array, value)               \
    {                                              \
        *(array) = arr_add_front(*(array), value); \
    }

#define arr_get(type, array, index) ({                                       \
    size_t _index = (index); /* check type */                                \
    if (_index >= (array).size) {                                            \
        fprintf(                                                             \
            stderr,                                                          \
            "%s:%i arr_get index %zu out of bounds for array of size %zu\n", \
            __FILE__,                                                        \
            __LINE__,                                                        \
            _index,                                                          \
            (array).size);                                                   \
        fflush(stderr);                                                      \
        abort();                                                             \
    }                                                                        \
    &((type*)((array).data))[_index]; /* Value returned. */                  \
})

#define arr_first(type, array) ({                                 \
    if ((array).size == 0) {                                      \
        fprintf(                                                  \
            stderr,                                               \
            "%s:%i arr_first called but array has no elements\n", \
            __FILE__,                                             \
            __LINE__);                                            \
        fflush(stderr);                                           \
        abort();                                                  \
    }                                                             \
    &((type*)((array).data))[0]; /* Value returned. */            \
})

#define arr_last(type, array) ({                                      \
    if ((array).size == 0) {                                          \
        fprintf(                                                      \
            stderr,                                                   \
            "%s:%i arr_last called but array has no elements\n",      \
            __FILE__,                                                 \
            __LINE__);                                                \
        fflush(stderr);                                               \
        abort();                                                      \
    }                                                                 \
    &((type*)((array).data))[(array).size - 1]; /* Value returned. */ \
})

// Creates a view of a subslide of the given array.
// This does not create a copy.
#define arr_view(type, array, start, end) ({                                   \
    size_t _start = (start); /* check type */                                  \
    size_t _end = (end); /* check type */                                      \
    if (_end < start || _end > (array).size) {                                 \
        fprintf(                                                               \
            stderr,                                                            \
            "%s:%i arr_view invalid range [%zu, %zu] for array of size %zu\n", \
            __FILE__,                                                          \
            __LINE__,                                                          \
            _start,                                                            \
            _end,                                                              \
            (array).size);                                                     \
        fflush(stderr);                                                        \
        abort();                                                               \
    }                                                                          \
    type* data = (type*)(array).data + start;                                  \
    (const Array) { .data = data, .size = end - start };                       \
})

// Creates a shallow copy of a subslice of the given array.
// NOTE: still mallocs for an empty array
#define arr_slice(type, array, start, end) ({                                   \
    size_t _start = (start); /* check type */                                   \
    size_t _end = (end); /* check type */                                       \
    if (_end < start || _end > (array).size) {                                  \
        fprintf(                                                                \
            stderr,                                                             \
            "%s:%i arr_slice invalid range [%zu, %zu] for array of size %zu\n", \
            __FILE__,                                                           \
            __LINE__,                                                           \
            _start,                                                             \
            _end,                                                               \
            (array).size);                                                      \
        fflush(stderr);                                                         \
        abort();                                                                \
    }                                                                           \
    type* data = malloc((_end - _start) * sizeof(type));                        \
    memcpy(data, (array).data, (_end - _start) * sizeof(type));                 \
    (Array) { .data = data, .size = end - start };                              \
})

// Runs BLOCK for each element in ARRAY. Element is declared with name ELEM_NAME.
// INDEX_NAME is used as loop variable.
#define arr_iter(type, array, indexName, elemName, block)                   \
    {                                                                       \
        for (size_t indexName = 0; indexName < (array).size; indexName++) { \
            type* elemName = arr_get(type, array, indexName);               \
            { block; }                                                      \
        }                                                                   \
    }

#define arr_map(type, array, indexName, elemName, mapBlock) ({                    \
    Array _output = arr_empty;                                                    \
    {                                                                             \
        arr_iter(type, array, indexName, elemName, arr_push(&_output, mapBlock)); \
    };                                                                            \
    _output;                                                                      \
})

#define arr_free(type, array, callback)                      \
    {                                                        \
        arr_iter(type, array, i, value, (callback)(*value)); \
        free((array).data);                                  \
    }

#define arr_free_ptr(type, array, callback)                 \
    {                                                       \
        arr_iter(type, array, i, value, (callback)(value)); \
        free((array).data);                                 \
    }

// Compares the bytes in two arrays of type TYPE
#define arr_memcmp(type, array1, array2) (                                         \
    (array1).size == (array2).size                                                 \
        ? (array1).data == NULL                                                    \
            || (array2).data == NULL                                               \
            || memcmp(array1.data, array2.data, (array1).size * sizeof(type)) == 0 \
        : false)

#define arr_copy(type, array) ({                                 \
    void* data = NULL;                                           \
    if ((array).size > 0) {                                      \
        data = malloc(sizeof(type) * (array).size);              \
        memcpy(data, (array).data, sizeof(type) * (array).size); \
    }                                                            \
    (Array) { .size = (array).size, .data = data };              \
})

// Extracts a range of elements from the array. Returns a new array.
#define arr_extract(type, array, start, end) ( \
    arr_copy(type, arr_view(type, array, start, end)))
