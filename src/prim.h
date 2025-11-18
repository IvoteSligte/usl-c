#pragma once

#include <stdbool.h>

// NOTE: just use a char instead of const char* ?
typedef struct {
    const char* name;
} Prim;

extern const Prim PRIM_NO_TYPE;
extern const Prim PRIM_BOOL;
extern const Prim PRIM_INT;
extern const Prim PRIM_UINT;
extern const Prim PRIM_FLOAT;
extern const Prim PRIM_NORM;

// Get the primitive type with the given name, or return NULL if no such primitive exists.
const Prim* getPrim(const char* name);

// Returns true if this name corresponds to a primitive type.
bool isPrim(const char* name);

// Checks if a pointer points directly to a PRIM_* declaration.
bool isPrimPtr(const void* ptr) __attribute__((nonnull));

bool isPrimNumeric(const Prim* type) __attribute__((nonnull));

bool isPrimInteger(const Prim* type) __attribute__((nonnull));

bool isPrimSigned(const Prim* type) __attribute__((nonnull));

bool canPrimCoerceTo(const Prim* sub, const Prim* super) __attribute__((nonnull));

const Prim* superPrim(const Prim* left, const Prim* right) __attribute__((nonnull));

