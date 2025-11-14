#pragma once

#include "ast.h"
#include "check/env.h"
#include "check/sltype.h"

// TODO: assimilate this file into ../check.h
bool checkTypeEquals(Array* errors, const char* errPrefix, Span span, SLType srcType, SLType dstType);

SLType checkType(Array* errors, const Env* env, Type* type);
SLType checkExpr(Array* errors, const Env* env, Expr* expr);
void checkStmt(Array* errors, Env* env, const SLType returnType, Stmt* stmt);
void checkFunction(Array* errors, Env* env, Function* function);
void checkBuffer(Array* errors, Env* env, Buffer* buffer);
void checkStruct(Array* errors, Env* env, Struct* struc);
void checkConstant(Array* errors, Env* env, Constant* constant);
void checkImport(Array* errors, Env* env, Import* import);
Array check(File* file);
