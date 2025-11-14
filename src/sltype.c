#include "format.h"
#include "prim.h"
#include "sltype.h"

const SLType SLTYPE_ERR = { .def.raw = NULL, .dimensions = arr_empty };
const SLType SLTYPE_NO_TYPE = { .def.prim = &PRIM_NO_TYPE, .dimensions = arr_empty };
const SLType SLTYPE_BOOL = { .def.prim = &PRIM_BOOL, .dimensions = arr_empty };
const SLType SLTYPE_INT = { .def.prim = &PRIM_INT, .dimensions = arr_empty };
const SLType SLTYPE_UINT = { .def.prim = &PRIM_UINT, .dimensions = arr_empty };
const SLType SLTYPE_FLOAT = { .def.prim = &PRIM_FLOAT, .dimensions = arr_empty };

SLType typeToSLType(Type type) {
    return (SLType) {
        .def = type.def,
        .dimensions = arr_copy(int32_t, type.dimensions),
    };
}

SLType typeToSLTypeView(Type type) {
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

bool typeBaseEquals(TypeDef left, TypeDef right) {
    if (left.raw == right.raw) {
        return true;
    }
    if (isPrimPtr(left.raw) && isPrimPtr(right.raw)) {
        return canPrimCoerceTo(left.prim, right.prim)
            || canPrimCoerceTo(right.prim, left.prim);
    }
    return false;
}

bool typeDimEquals(SLType left, SLType right) {
    return arr_memcmp(int32_t, left.dimensions, right.dimensions);
}

bool typeEquals(SLType left, SLType right) {
    return typeBaseEquals(left.def, right.def) && typeDimEquals(left, right);
}

bool canAddTypes(SLType left, SLType right) {
    return isPrimNumeric(left.def.raw) && typeEquals(left, right);
}

bool canMulTypes(SLType left, SLType right) {
    return isPrimNumeric(left.def.raw)
        && typeBaseEquals(left.def, right.def)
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

const char* typeBaseString(TypeDef type) {
    return isPrimPtr(type.raw) ? type.prim->name : type.struc->name.name;
}

// Returns a string representation of this type.
char* typeString(SLType type) {
    char* s = strdup(typeBaseString(type.def));

    for (size_t i = 0; i < type.dimensions.size; i++) {
        char* newS = strFormat("%s[%i]", s, *arr_get(int32_t, type.dimensions, i));
        free(s);
        s = newS;
    }
    return s;
}

void freeSLType(SLType type) {
    free(type.dimensions.data);
}
