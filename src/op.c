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
    case opAnd:
        return "&&";
    case opOr:
        return "||";
    case opBitAnd:
        return "&";
    case opBitOr:
        return "|";
    case opXor:
        return "^";
    case opShl:
        return "<<";
    case opShr:
        return ">>";
    }
}

const char* unaryOpString(UnaryOp value) {
    switch (value) {
    case opNeg:
        return "-";
    case opNot:
        return "!";
    case opFlip:
        return "~";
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
