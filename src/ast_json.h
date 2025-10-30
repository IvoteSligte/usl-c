#pragma once
#include "ast.h"
#include <stdio.h>

typedef char* Json;

Json jsExprKind(ExprKind value)
{
    switch (value) {
    case exInt:
        return "int";
    case exFloat:
        return "float";
    case exIdent:
        return "ident";
    case exFnCall:
        return "fnCall";
    case exBinary:
        return "binary";
    case exMember:
        return "member";
    case exNegate:
        return "negate";
    }
}

Json jsBinaryOp(BinaryOp value)
{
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

Json jsStmtKind(StmtKind value)
{
    switch (value) {
    case stVarDecl:
        return "varDecl";
    case stExpr:
        return "expr";
    case stAssign:
        return "assign";
    case stReturn:
        return "return";
    }
}
