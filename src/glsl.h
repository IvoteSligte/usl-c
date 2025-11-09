#pragma once

#include "ast.h"

// TODO: use pointers for everything?

// Preprocesses the file for GLSL emission.
// Returns an array of additional struct definitions.
Array glslPPFile(File* file);

const char* binaryOpToGLSL(BinaryOp binaryOp);

char* typedVarToGLSL(const TypedVar var);
char* paramToGLSL(const Param param);
char* fnCallToGLSL(const FnCall fnCall);
char* constructToGLSL(const Construct construct);
char* binaryExprToGLSL(const BinaryExpr binaryExpr);
char* memberExprToGLSL(const MemberExpr memberExpr);
char* negateToGLSL(const Negate negate);
char* exprToGLSL(const Expr expr);
char* typeToGLSL(const Type type);
char* varDeclToGLSL(const VarDecl varDecl);
char* assignToGLSL(const Assign assign);
char* returnToGLSL(const Return returnStmt);
char* stmtToGLSL(const Stmt stmt);
char* importToGLSL(const Import import);
char* constantToGLSL(const Constant constant);
char* uniformToGLSL(const Uniform uniform);
char* bufferToGLSL(const Buffer buffer);
char* fieldToGLSL(const Field field);
char* structToGLSL(const Struct struc);
char* argToGLSL(const Arg arg);
char* functionToGLSL(const Function function);
char* fileToGLSL(File file);
