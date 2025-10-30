#pragma once

#include "ast.h"

Expr mkIntExpr(int32_t value);

Expr mkFloatExpr(float value);

Expr mkIdentExpr(Ident ident);

Expr mkFnCall(Ident name, Array params);

Param mkUnnamedParam(Expr expr);

Param mkNamedParam(Ident name, Expr expr);

Expr mkBinaryExpr(BinaryOp op, Expr left, Expr right);

Expr mkMemberExpr(Expr expr, Ident member);

Expr mkNegate(Expr expr);

Type mkIdentType(Ident ident);

Type mkArrayType(Type element, int32_t size);

Stmt mkVarDecl(Ident name, Type type, Expr value);

Stmt mkExprStmt(Expr expr);

Stmt mkAssign(Ident name, Expr value);

Stmt mkReturn(Expr expr);
