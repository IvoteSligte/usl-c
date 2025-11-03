#include "alloc.h"
#include "ast.h"

Expr mkIntExpr(int32_t value) {
    return (Expr) {
        .kind = exInt,
        .intLit = value,
    };
}

Expr mkFloatExpr(float value) {
    return (Expr) {
        .kind = exFloat,
        .floatLit = value,
    };
}

Expr mkVarExpr(Ident name) {
    return (Expr) {
        .kind = exVar,
        .varName = name,
    };
}

Expr mkFnCall(Ident name, Array params) {
    return (Expr) {
        .kind = exFnCall,
        .fnCall = (FnCall) { .name = name, .params = params },
    };
}

Param mkParam(Expr expr) {
    return (Param) {
        .named = false,
        .expr = alloc(expr),
    };
}

Param mkNamedParam(Ident name, Expr expr) {
    return (Param) {
        .named = true,
        .name = name,
        .expr = alloc(expr),
    };
}

Expr mkBinaryExpr(BinaryOp op, Expr left, Expr right) {
    return (Expr) {
        .kind = exBinary,
        .binary = (BinaryExpr) { .op = op, .left = alloc(left), .right = alloc(right) },
    };
}

Expr mkMemberExpr(Expr expr, Ident member) {
    return (Expr) {
        .kind = exMember,
        .member = (MemberExpr) { .expr = alloc(expr), .member = member },
    };
}

Expr mkNegate(Expr expr) {
    return (Expr) {
        .kind = exNegate,
        .negate = (Negate) { .expr = alloc(expr) },
    };
}

Type mkNoType() {
    return (Type) {
        .name = (Ident) { .name = strdup("") },
        .dimensions = (Array) { .size = 0 },
    };
}

Type mkType(Ident name) {
    return (Type) {
        .name = name,
        .dimensions = (Array) { .size = 0 },
    };
}

Type mkArrayType(Ident name, Array dimensions) {
    return (Type) {
        .name = name,
        .dimensions = dimensions,
    };
}

Stmt mkVarDecl(Ident name, Type type, Expr value) {
    return (Stmt) {
        .kind = stVarDecl,
        .varDecl = (VarDecl) { .name = name, .type = type, .value = value },
    };
}

Stmt mkExprStmt(Expr expr) {
    return (Stmt) {
        .kind = stExpr,
        .expr = expr,
    };
}

Stmt mkAssign(Ident name, Expr value) {
    return (Stmt) {
        .kind = stAssign,
        .assign = (Assign) { .name = name, .value = value },
    };
}

Stmt mkReturn(Expr expr) {
    return (Stmt) {
        .kind = stReturn,
        .returnStmt = (Return) { .expr = expr },
    };
}
