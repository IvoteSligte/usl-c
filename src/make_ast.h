#pragma once

#include "ast.h"

Ident mkIdent(Span span, char* name);

Expr mkIntExpr(Span span, int32_t value);

Expr mkFloatExpr(Span span, float value);

Expr mkBoolExpr(Span span, bool value);

Expr mkVarExpr(Ident name);

Expr mkFnCall(Span span, Ident name, Array params);

Expr mkArrayCall(Span span, Type type, Array params);

Expr mkConstruct(Span span, Ident name, Array props);

Param mkParam(Span span, Expr expr);

Prop mkProp(Span span, Ident name, Expr expr);

Expr mkBinaryExpr(Span span, BinaryOp op, Expr left, Expr right);

Expr mkMemberExpr(Span span, Expr expr, Ident member);

Expr mkIndexExpr(Span span, Expr expr, Expr index);

Expr mkUnaryExpr(Span span, UnaryOp op, Expr expr);

Type mkNoType();

Type mkType(Span span, Ident name);

Type mkArrayType(Span span, Ident name, Array dimensions);

TypedVar mkTypedVar(Span span, Ident name, Type type);

VarDecl mkVarDecl(Span span, TypedVar var, Expr expr);

Stmt mkExprStmt(Span span, Expr expr);

Assign mkAssign(Span span, AssignOp op, Ident name, Expr expr);

Stmt mkEmptyReturn(Span span);

Stmt mkReturn(Span span, Expr expr);

Stmt mkIfStmt(Span span, Expr cond, Array stmts);

Stmt mkForLoop(Span span, VarDecl decl, Expr cond, Assign step, Array stmts);

Import mkImport(Span span, Ident name);

Constant mkConstant(Span span, TypedVar var, Expr expr);

Uniform mkUniform(Span span, TypedVar var);

Buffer mkBuffer(Span span, TypedVar var);

Struct mkStruct(Span span, Ident name, Array fields);

Function mkFunction(Span span, Ident name, Array args, Type returnType, Array stmts);

Imports mkImports(Span span, Array imports);

Constants mkConstants(Span span, Array constants);

Structs mkStructs(Span span, Array structs);

Uniforms mkUniforms(Span span, Array uniforms);

Buffers mkBuffers(Span span, Array buffers);

Functions mkFunctions(Span span, Array functions);

File mkFile(
    Imports imports,
    Constants constants,
    Structs structs,
    Uniforms uniforms,
    Buffers buffers,
    Functions functions,
    Function main);
