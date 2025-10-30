#include "ast.h"
#include "alloc.h"

Expr mkIntExpr(int32_t value)
{
    return (Expr) {
        .intExpr = (IntExpr) { .kind = exInt, .value = value },
    };
}

Expr mkFloatExpr(float value)
{
    return (Expr) {
        .floatExpr = (FloatExpr) { .kind = exFloat, .value = value },
    };
}

Expr mkIdentExpr(Ident ident)
{
    return (Expr) {
        .identExpr = (IdentExpr) { .kind = exIdent, .ident = ident },
    };
}

Expr mkFnCall(Ident name, Array params)
{
    return (Expr) {
        .fnCall = (FnCall) { .kind = exFnCall, .name = name, .params = params },
    };
}

Param mkUnnamedParam(Expr expr)
{
    return (Param) {
        .unnamed = (UnnamedParam) { .kind = pUnnamed, .expr = alloc(expr) },
    };
}

Param mkNamedParam(Ident name, Expr expr)
{
    return (Param) {
        .named = (NamedParam) { .kind = pNamed, .name = name, .expr = alloc(expr) },
    };
}

Expr mkBinaryExpr(BinaryOp op, Expr left, Expr right)
{
    return (Expr) {
        .binaryExpr = (BinaryExpr) { .kind = exBinary, .op = op, .left = alloc(left), .right = alloc(right) },
    };
}

Expr mkMemberExpr(Expr expr, Ident member)
{
    return (Expr) {
        .memberExpr = (MemberExpr) { .kind = exMember, .expr = alloc(expr), .member = member },
    };
}

Expr mkNegate(Expr expr)
{
    return (Expr) {
        .negate = (Negate) { .kind = exNegate, .expr = alloc(expr) },
    };
}

Type mkIdentType(Ident ident)
{
    return (Type) {
        .ident = (IdentType) { .kind = tyIdent, .ident = ident },
    };
}

Type mkArrayType(Type element, int32_t size)
{
    return (Type) {
        .array = (ArrayType) { .kind = tyArray, .element = alloc(element), .size = size },
    };
}

Stmt mkVarDecl(Ident name, Type type, Expr value)
{
    return (Stmt) {
        .varDecl = (VarDecl) { .kind = stVarDecl, .name = name, .type = type, .value = value },
    };
}

Stmt mkExprStmt(Expr expr)
{
    return (Stmt) {
        .expr = (ExprStmt) { .kind = stExpr, .expr = expr },
    };
}

Stmt mkAssign(Ident name, Expr value)
{
    return (Stmt) {
        .assign = (Assign) { .kind = stAssign, .name = name, .value = value },
    };
}

Stmt mkReturn(Expr expr)
{
    return (Stmt) {
        .returnStmt = (Return) { .kind = stReturn, .expr = expr },
    };
}
