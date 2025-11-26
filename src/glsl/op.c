#include "./ast.h"

const char* glBinaryOpString(GLBinaryOp value) {
    switch (value) {
    case glopAdd:
        return "+";
    case glopSub:
        return "-";
    case glopMul:
        return "*";
    case glopDiv:
        return "/";
    case glopEq:
        return "==";
    case glopNeq:
        return "!=";
    case glopLeq:
        return "<=";
    case glopGeq:
        return ">=";
    case glopLt:
        return "<";
    case glopGt:
        return ">";
    case glopAnd:
        return "&&";
    case glopOr:
        return "||";
    case glopBitAnd:
        return "&";
    case glopBitOr:
        return "|";
    case glopXor:
        return "^";
    case glopShl:
        return "<<";
    case glopShr:
        return ">>";
    }
}

const char* glUnaryOpString(GLUnaryOp value) {
    switch (value) {
    case glopNeg:
        return "-";
    case glopNot:
        return "!";
    case glopFlip:
        return "~";
    }
}

const char* glAssignOpString(GLAssignOp value) {
    switch (value) {
    case glassNormal:
        return "=";
    case glassAdd:
        return "+=";
    case glassSub:
        return "-=";
    case glassMul:
        return "*=";
    case glassDiv:
        return "/=";
    }
}
