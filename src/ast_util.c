#include "ast.h"

const char* binaryOpString(BinaryOp value) {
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

const char* assignOpString(AssignOp value) {
    switch (value) {
    case assNormal:
        return "=";
    case assAdd:
        return "+=";
    case assSub:
        return "-=";
    case assMul:
        return "*=";
    case assDiv:
        return "/=";
    }
}
