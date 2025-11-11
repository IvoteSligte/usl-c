#pragma once

#include "ast.h"

void freeIdent(Ident* ident);
void freeType(Type* type);
void freeTypedVar(TypedVar* var);
void freeParam(Param* param);
void freeArrCall(ArrayCall* arrCall);
void freeFnCall(FnCall* fnCall);
void freeProp(Prop* prop);
void freeConstruct(Construct* construct);
void freeBinaryExpr(BinaryExpr* binary);
void freeMemberExpr(MemberExpr* member);
void freeUnaryExpr(UnaryExpr* unary);
void freeExpr(Expr* expr);
void freeImport(Import* import);
void freeConstant(Constant* constant);
void freeUniform(Uniform* uniform);
void freeBuffer(Buffer* buffer);
void freeField(Field* field);
void freeStruct(Struct* struc);
void freeArg(Arg* arg);
void freeVarDecl(VarDecl* varDecl);
void freeAssign(Assign* assign);
void freeReturn(Return* returnStmt);
void freeStmt(Stmt* stmt);
void freeFunction(Function* function);
void freeFile(File file);
