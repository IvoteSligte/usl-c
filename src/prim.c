#include "prim.h"
#include <assert.h>
#include <stddef.h>
#include <string.h>

// NOTE: maybe do struct Prim { const char* name; const char* base }
//     since types such as N are just subtypes of F
//     maybe abs(I) -> UI, which is an unsigned subtype of I
//     that is convertible to both U and I implictly
//     then perhaps N should be called NF for consistency

const Prim PRIM_NO_TYPE = (Prim) { .name = "<no_type>" };
const Prim PRIM_BOOL = (Prim) { .name = "B" };
const Prim PRIM_INT = (Prim) { .name = "I" };
const Prim PRIM_UINT = (Prim) { .name = "U" };
const Prim PRIM_FLOAT = (Prim) { .name = "F" };
const Prim PRIM_NORM = (Prim) { .name = "NF" };

static const Prim* const PRIMITIVES[] = {
    &PRIM_NO_TYPE,
    &PRIM_BOOL,
    &PRIM_INT,
    &PRIM_UINT,
    &PRIM_FLOAT,
    &PRIM_NORM,
};

static const size_t NUM_PRIMITIVES = sizeof(PRIMITIVES) / sizeof(PRIMITIVES[0]);

const Prim* getPrim(const char* name) {
    for (size_t i = 0; i < NUM_PRIMITIVES; i++) {
        if (strcmp(name, PRIMITIVES[i]->name) == 0) {
            return PRIMITIVES[i];
        }
    }
    return NULL;
}

bool isPrim(const char* name) {
    return getPrim(name) != NULL;
}

bool isPrimPtr(const void* ptr) {
    for (size_t i = 0; i < NUM_PRIMITIVES; i++) {
        if (ptr == PRIMITIVES[i]) {
            return true;
        }
    }
    return false;
}

bool isPrimNumeric(const Prim* type) {
    return type == &PRIM_UINT || type == &PRIM_INT || type == &PRIM_NORM || type == &PRIM_FLOAT;
}

bool isPrimInteger(const Prim* type) {
    return type == &PRIM_UINT || type == &PRIM_INT;
}

bool isPrimSigned(const Prim* type) {
    return type == &PRIM_INT || type == &PRIM_NORM || type == &PRIM_FLOAT;
}

bool canPrimCoerceTo(const Prim* sub, const Prim* super) {
    if (sub == super) {
        return true;
    }
    if (super == &PRIM_FLOAT) {
        return sub == &PRIM_NORM || sub == &PRIM_INT || sub == &PRIM_UINT;
    }
    if (super == &PRIM_INT) {
        return sub == &PRIM_UINT;
    }
    return true;
}

const Prim* superPrim(const Prim* left, const Prim* right) {
    if (canPrimCoerceTo(left, right)) {
        return right;
    } else {
        assert(canPrimCoerceTo(right, left));
        return left;
    }
}
