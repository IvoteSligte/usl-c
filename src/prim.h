#pragma once

#include <stdbool.h>

// TODO: just use a char instead of const char* ?
typedef struct {
    const char* name;
} Prim;

extern const Prim PRIM_NO_TYPE;
extern const Prim PRIM_BOOL;
extern const Prim PRIM_INT;
extern const Prim PRIM_UINT;
extern const Prim PRIM_FLOAT;
extern const Prim PRIM_NORM;

// Checks if a pointer points directly to a PRIM_* declaration.
bool isPrim(const void* ptr);

bool canPrimCoerceToFloat(const char* type) __attribute__((nonnull));

bool isPrimNumeric(const char* type) __attribute__((nonnull));

bool isPrimSigned(const char* type) __attribute__((nonnull));

bool canPrimCoerceTo(const char* sub, const char* super) __attribute__((nonnull));
