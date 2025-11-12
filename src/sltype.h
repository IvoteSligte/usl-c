#include "array.h"
#include "ast.h"

// A SpanLess Type
typedef struct {
    TypeDef def;
    // Array of int32_t
    // dimensions.size == 0 for a scalar
    Array dimensions;
} SLType;

extern const SLType ERR_SLTYPE;
extern const SLType NO_TYPE_SLTYPE;
extern const SLType BOOL_SLTYPE;
extern const SLType INT_SLTYPE;
extern const SLType UINT_SLTYPE;
extern const SLType FLOAT_SLTYPE;

// Returns an SLType copy of TYPE;
SLType typeToSLType(Type type);
// Returns an SLType non-owning view of TYPE;
SLType typeToSLTypeView(Type type);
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

void freeSLType(SLType type);
