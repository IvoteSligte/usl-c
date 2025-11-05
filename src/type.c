#include "type.h"
#include <string.h>

bool canTypeCoerceToFloat(const char* type) {
    return strcmp(type, "B") == 0
        || strcmp(type, "I") == 0
        || strcmp(type, "U") == 0
        || strcmp(type, "N") == 0
        || strcmp(type, "F") == 0;
}

bool isTypeNumeric(const char* type) {
    return strcmp(type, "B") == 0
        || strcmp(type, "I") == 0
        || strcmp(type, "U") == 0
        || strcmp(type, "N") == 0
        || strcmp(type, "F") == 0;
}

bool isTypeSigned(const char* type) {
    return strcmp(type, "I") == 0
        || strcmp(type, "N") == 0
        || strcmp(type, "F") == 0;
}

bool canScalarTypeCoerceTo(const char* sub, const char* super) {
    // NOTE: maybe just check if type is non-primitive since those can't coerce to anything ?
    //     and then check other rules

    if (strcmp(sub, super) == 0) {
        return true;
    }
    if (strcmp(super, "F") == 0) {
        return canTypeCoerceToFloat(sub);
    }
    if (strcmp(sub, "B") == 0) {
        return isTypeNumeric(super);
    }
    return true;
}

bool canScalarTypesCoerce(const char* left, const char* right) {
    return canScalarTypeCoerceTo(left, right) || canScalarTypeCoerceTo(right, left);
}
