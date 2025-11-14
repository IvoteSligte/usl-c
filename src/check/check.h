#pragma once

#include "ast.h"
#include "env.h"

// TODO: assimilate this file into ../check.h

void checkType(Array* errors, const Env* env, Type* type);
void checkExpr(Array* errors, const Env* env, Expr* expr);
void checkStmt(Array* errors, Env* env, Stmt* stmt);
void checkFunction(Array* errors, Env* env, Function* function);
void checkBuffer(Array* errors, Env* env, Buffer* buffer);
void checkStruct(Array* errors, Env* env, Struct* struc);
void checkConstant(Array* errors, Env* env, Constant* constant);
void checkImport(Array* errors, Env* env, Import* import);
Array check(File* file);
