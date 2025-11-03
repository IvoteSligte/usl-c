#pragma once

#include "ast.h"

Expr mkIntExpr(int32_t value);

Expr mkFloatExpr(float value);

Expr mkVarExpr(Ident name);

Expr mkFnCall(Ident name, Array params);

Param mkParam(Expr expr);

Param mkNamedParam(Ident name, Expr expr);

Expr mkBinaryExpr(BinaryOp op, Expr left, Expr right);

Expr mkMemberExpr(Expr expr, Ident member);

Expr mkNegate(Expr expr);

Type mkNoType();

Type mkType(Ident name);

Type mkArrayType(Ident name, Array dimensions);

Stmt mkVarDecl(Ident name, Type type, Expr value);

Stmt mkExprStmt(Expr expr);

Stmt mkAssign(Ident name, Expr value);

Stmt mkReturn(Expr expr);
