
#include "ast.h"

const Prim PRIM_NO_TYPE = (Prim) { .name = "<no_type>" };

const Prim PRIM_BOOL = (Prim) { .name = "B" };
const Prim PRIM_INT = (Prim) { .name = "I" };
const Prim PRIM_UINT = (Prim) { .name = "U" };
const Prim PRIM_FLOAT = (Prim) { .name = "F" };
const Prim PRIM_NORM = (Prim) { .name = "N" };

bool isPrim(const void* ptr) {
    return ptr == &PRIM_BOOL || ptr == &PRIM_INT || ptr == &PRIM_UINT || ptr == &PRIM_FLOAT;
}

char* binaryOpString(BinaryOp value) {
    switch (value) {
    case opAdd:
        return "+";
    case opSub:
        return "-";
    case opMul:
        return "*";
    case opDiv:
        return "/";
    case opEq:
        return "==";
    case opNeq:
        return "!=";
    case opLeq:
        return "<=";
    case opGeq:
        return ">=";
    case opLt:
        return "<";
    case opGt:
        return ">";
    }
}
