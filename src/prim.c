#include "prim.h"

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
const Prim PRIM_NORM = (Prim) { .name = "N" };

bool isPrim(const void* ptr) {
    return ptr == &PRIM_NO_TYPE
        || ptr == &PRIM_BOOL
        || ptr == &PRIM_INT
        || ptr == &PRIM_UINT
        || ptr == &PRIM_FLOAT
        || ptr == &PRIM_NORM;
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
