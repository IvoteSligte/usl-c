#pragma once

#include "ast.h"

// TODO: use pointers for everything?

// Preprocesses the file for GLSL emission.
// Returns an array of additional struct definitions.
Array glslPPFile(File* file);

const char* binaryOpToGLSL(BinaryOp binaryOp);

char* typedVarToGLSL(TypedVar var);
char* paramToGLSL(Param param);
char* fnCallToGLSL(FnCall fnCall);
char* constructToGLSL(Construct construct);
char* binaryExprToGLSL(BinaryExpr binaryExpr);
char* memberExprToGLSL(MemberExpr memberExpr);
char* negateToGLSL(Negate negate);
char* exprToGLSL(Expr expr);
char* typeToGLSL(Type type);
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
char* fileToGLSL(File file);
