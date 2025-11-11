#include "format.h"
#include "prim.h"
#include "sltype.h"

const SLType ERR_SLTYPE = { .def.raw = NULL, .dimensions = arr_empty };
const SLType NO_TYPE_SLTYPE = { .def.prim = &PRIM_NO_TYPE, .dimensions = arr_empty };
const SLType BOOL_SLTYPE = { .def.prim = &PRIM_BOOL, .dimensions = arr_empty };
const SLType INT_SLTYPE = { .def.prim = &PRIM_INT, .dimensions = arr_empty };
const SLType UINT_SLTYPE = { .def.prim = &PRIM_UINT, .dimensions = arr_empty };
const SLType FLOAT_SLTYPE = { .def.prim = &PRIM_FLOAT, .dimensions = arr_empty };

SLType typeToSLType(Type type) {
    return (SLType) {
        .def = type.def,
        .dimensions = type.dimensions,
    };
}

bool isErrType(SLType type) {
    return type.def.raw == NULL;
}

bool isTypeArray(SLType type) {
    return type.dimensions.size > 0;
}

bool isTypeScalar(SLType type) {
    return type.dimensions.size == 0;
}

bool typeBaseEquals(SLType left, SLType right) {
    if (left.def.raw == right.def.raw) {
        return true;
    }
    if (isPrim(left.def.raw) && isPrim(right.def.raw)) {
        return canPrimCoerceTo(left.def.prim, right.def.prim)
            || canPrimCoerceTo(right.def.prim, left.def.prim);
    }
    return false;
}

bool typeDimEquals(SLType left, SLType right) {
    return arr_memcmp(int32_t, left.dimensions, right.dimensions);
}

bool typeEquals(SLType left, SLType right) {
    return typeBaseEquals(left, right) && typeDimEquals(left, right);
}

bool canAddTypes(SLType left, SLType right) {
    return isPrimNumeric(left.def.raw) && typeEquals(left, right);
}

bool canMulTypes(SLType left, SLType right) {
    return isPrimNumeric(left.def.raw)
        && typeBaseEquals(left, right)
        && (
            // either both are equally sized arrays
            typeDimEquals(left, right)
            // or one of them is scalar
            || (isTypeScalar(left) || isTypeScalar(right)));
}

bool canOrderTypes(SLType left, SLType right) {
    return isPrimNumeric(left.def.raw) && typeEquals(left, right);
}

bool canBitManipTypes(SLType left, SLType right) {
    return isPrimInteger(left.def.raw) && isPrimInteger(right.def.raw) && left.def.raw == right.def.raw;
}

// Returns a string representation of this type.
char* typeString(SLType type) {
    char* s = strdup(isPrim(type.def.raw) ? type.def.prim->name : type.def.struc->name.name);

    for (size_t i = 0; i < type.dimensions.size; i++) {
        char* newS = strFormat("%s[%i]", s, *arr_get(int32_t, type.dimensions, i));
        free(s);
        s = newS;
    }
    return s;
}
