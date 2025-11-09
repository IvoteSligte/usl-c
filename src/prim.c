#include "prim.h"
#include <string.h>

const Prim PRIM_NO_TYPE = (Prim) { .name = "<no_type>" };
const Prim PRIM_BOOL =  (Prim) { .name = "B" };
const Prim PRIM_INT =   (Prim) { .name = "I" };
const Prim PRIM_UINT =  (Prim) { .name = "U" };
const Prim PRIM_FLOAT = (Prim) { .name = "F" };
const Prim PRIM_NORM =  (Prim) { .name = "N" };

bool isPrim(const void* ptr) {
    return ptr == &PRIM_BOOL || ptr == &PRIM_INT || ptr == &PRIM_UINT || ptr == &PRIM_FLOAT;
}

bool canPrimCoerceToFloat(const char* type) {
    return strcmp(type, "B") == 0
        || strcmp(type, "I") == 0
        || strcmp(type, "U") == 0
        || strcmp(type, "N") == 0
        || strcmp(type, "F") == 0;
}

bool isPrimNumeric(const char* type) {
    return strcmp(type, "B") == 0
        || strcmp(type, "I") == 0
        || strcmp(type, "U") == 0
        || strcmp(type, "N") == 0
        || strcmp(type, "F") == 0;
}

bool isPrimSigned(const char* type) {
    return strcmp(type, "I") == 0
        || strcmp(type, "N") == 0
        || strcmp(type, "F") == 0;
}

bool canPrimCoerceTo(const char* sub, const char* super) {
    if (strcmp(sub, super) == 0) {
        return true;
    }
    if (strcmp(super, "F") == 0) {
        return canPrimCoerceToFloat(sub);
    }
    if (strcmp(sub, "B") == 0) {
        return isPrimNumeric(super);
    }
    return true;
}

bool canScalarTypesCoerce(const char* left, const char* right) {
    return canPrimCoerceTo(left, right) || canPrimCoerceTo(right, left);
}
