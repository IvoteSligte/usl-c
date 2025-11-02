#include "alloc.h"
#include "ast.h"

Expr mkIntExpr(int32_t value)
{
    return (Expr) {
        .kind = exInt,
        .intLit = value,
    };
}

Expr mkFloatExpr(float value)
{
    return (Expr) {
        .kind = exFloat,
        .floatLit = value,
    };
}

Expr mkVarExpr(Ident name)
{
    return (Expr) {
        .kind = exVar,
        .varName = name,
    };
}

Expr mkFnCall(Ident name, Array params)
{
    return (Expr) {
        .kind = exFnCall,
        .fnCall = (FnCall) { .name = name, .params = params },
    };
}

Param mkUnnamedParam(Expr expr)
{
    return (Param) {
        .kind = pUnnamed,
        .unnamed = (UnnamedParam) { .expr = alloc(expr) },
    };
}

Param mkNamedParam(Ident name, Expr expr)
{
    return (Param) {
        .kind = pNamed,
        .named = (NamedParam) { .name = name, .expr = alloc(expr) },
    };
}

Expr mkBinaryExpr(BinaryOp op, Expr left, Expr right)
{
    return (Expr) {
        .kind = exBinary,
        .binary = (BinaryExpr) { .op = op, .left = alloc(left), .right = alloc(right) },
    };
}

Expr mkMemberExpr(Expr expr, Ident member)
{
    return (Expr) {
        .kind = exMember,
        .member = (MemberExpr) { .expr = alloc(expr), .member = member },
    };
}

Expr mkNegate(Expr expr)
{
    return (Expr) {
        .kind = exNegate,
        .negate = (Negate) { .expr = alloc(expr) },
    };
}

Type mkNamedType(Ident name)
{
    return (Type) {
        .kind = tyName,
        .name = name,
    };
}

Type mkArrayType(Type element, int32_t size)
{
    return (Type) {
        .kind = tyArray,
        .array = (ArrayType) { .element = alloc(element), .size = size },
    };
}

Stmt mkVarDecl(Ident name, Type type, Expr value)
{
    return (Stmt) {
        .kind = stVarDecl,
        .varDecl = (VarDecl) { .name = name, .type = type, .value = value },
    };
}

Stmt mkExprStmt(Expr expr)
{
    return (Stmt) {
        .kind = stExpr,
        .expr = (ExprStmt) { .expr = expr },
    };
}

Stmt mkAssign(Ident name, Expr value)
{
    return (Stmt) {
        .kind = stAssign,
        .assign = (Assign) { .name = name, .value = value },
    };
}

Stmt mkReturn(Expr expr)
{
    return (Stmt) {
        .kind = stReturn,
        .returnStmt = (Return) { .expr = expr },
    };
}
