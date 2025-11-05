#pragma once

#include "ast.h"

char* positionToGLSL(Position position);
char* spanToGLSL(Span span);
char* identToGLSL(Ident ident);
char* exprKindToGLSL(ExprKind kind);
char* fnCallToGLSL(FnCall fnCall);
char* paramToGLSL(Param param);
char* binaryOpToGLSL(BinaryOp binaryOp);
char* binaryExprToGLSL(BinaryExpr binaryExpr);
char* memberExprToGLSL(MemberExpr memberExpr);
char* negateToGLSL(Negate negate);
char* exprToGLSL(Expr expr);
char* typeToGLSL(Type type);
char* stmtKindToGLSL(StmtKind stmtKind);
char* varDeclToGLSL(VarDecl varDecl);
char* assignToGLSL(Assign assign);
char* returnToGLSL(Return returnStmt);
char* stmtToGLSL(Stmt stmt);
char* importToGLSL(Import import);
char* constantToGLSL(Constant constant);
char* uniformToGLSL(Uniform uniform);
char* bufferToGLSL(Buffer buffer);
char* fieldToGLSL(Field field);
char* structToGLSL(Struct struc);
char* argToGLSL(Arg arg);
char* functionToGLSL(Function function);
char* importsToGLSL(Imports imports);
char* constantsToGLSL(Constants constants);
char* structsToGLSL(Structs structs);
char* uniformsToGLSL(Uniforms uniforms);
char* buffersToGLSL(Buffers buffers);
char* functionsToGLSL(Functions functions);
char* fileToGLSL(File file);
