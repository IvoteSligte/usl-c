#pragma once

#include "ast.h"
#include "prim.h"

// Pointer to a type definition.
// .raw can be NULL to indicate error.
// Use isPrim to determine whether this is a .prim or .struc .
typedef union {
    // Raw pointer. Only use for validity checking.
    const void* raw;
    // Primitive type.
    const Prim* prim;
    const Struct* struc;
} TypeDef;

// A SpanLess Type
typedef struct {
    TypeDef def;
    // Array of int32_t
    // dimensions.size == 0 for a scalar
    Array dimensions;
} SLType;

extern const SLType SLTYPE_ERR;
extern const SLType SLTYPE_NO_TYPE;
extern const SLType SLTYPE_BOOL;
extern const SLType SLTYPE_INT;
extern const SLType SLTYPE_UINT;
extern const SLType SLTYPE_FLOAT;

bool isErrType(SLType type);
bool isTypeArray(SLType type);
bool isTypeScalar(SLType type);

// returns true if the base types are equivalent, which includes implicit coersion
bool typeBaseEquals(TypeDef left, TypeDef right);
bool typeDimEquals(SLType left, SLType right);
bool typeEquals(SLType left, SLType right);

// addition: + -
bool canAddTypes(SLType left, SLType right);

// multiplication: * /
bool canMulTypes(SLType left, SLType right);

// ordering: <= >= < >
bool canOrderTypes(SLType left, SLType right);

// bit manipulation: << >> ^ & |
bool canBitManipTypes(SLType left, SLType right);

const char* typeBaseString(TypeDef type);
char* typeString(SLType type);

// Deallocates the SLType.
void freeSLType(SLType type);
