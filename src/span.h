#pragma once

#include <stdint.h>

// Position in a file.
typedef struct {
    uint32_t line;
    uint32_t column;
} Position;

// Range of bytes occupied by a token.
typedef struct {
    Position begin;
    Position end;
} Span;

inline Span joinSpans(Span left, Span right) {
    return (Span) {
        .begin = left.begin,
        .end = right.end,
    };
}

#define NO_SPAN ((Span) {                \
    .begin = { .line = 0, .column = 0 }, \
    .end = { .line = 0, .column = 0 },   \
})
