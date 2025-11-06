#pragma once

#include "ast.h"

Ident mkIdent(Span span, char* name);

Expr mkIntExpr(Span span, int32_t value);

Expr mkFloatExpr(Span span, float value);

Expr mkBoolExpr(Span span, bool value);

Expr mkVarExpr(Span span, Ident name);

Expr mkFnCall(Span span, Ident name, Array params);

Param mkParam(Span span, Expr expr);

Param mkNamedParam(Span span, Ident name, Expr expr);

Expr mkBinaryExpr(Span span, BinaryOp op, Expr left, Expr right);

Expr mkMemberExpr(Span span, Expr expr, Ident member);

Expr mkNegate(Span span, Expr expr);

Type mkNoType();

Type mkType(Span span, Ident name);

Type mkArrayType(Span span, Ident name, Array dimensions);

VarDecl mkVarDecl(Span span, Ident name, Type type, Expr expr);

Stmt mkExprStmt(Span span, Expr expr);

Assign mkAssign(Span span, Ident name, Expr expr);

Stmt mkReturn(Span span, Expr expr);

Stmt mkForLoop(Span span, VarDecl decl, Expr cond, Assign step, Array stmts);

Import mkImport(Span span, Ident name);

Constant mkConstant(Span span, Ident name, Type type, Expr expr);

Uniform mkUniform(Span span, Ident name, Type type);

Buffer mkBuffer(Span span, Ident name, Type type);

Field mkField(Span span, Ident name, Type type);

Struct mkStruct(Span span, Ident name, Array fields);

Arg mkArg(Span span, Ident name, Type type);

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
