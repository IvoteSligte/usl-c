#pragma once

#include "array.h"

typedef struct {
    char* name;
    // dimension <= 1 for a scalar.
    int32_t dimension;
} GLType;

typedef struct {
    char* name;
    GLType type;
} GLTypedVar;

typedef enum {
    glexNothing,
    glexInt,
    glexFloat,
    glexBool,
    glexVar,
    glexFnCall,
    glexBinary,
    glexMember,
    glexIndex,
    glexUnary,
} GLExprKind;

typedef char* GLVar;

typedef struct GLExpr GLExpr;

typedef struct GLFunction GLFunction;

typedef struct {
    char* name;
    Array params;
} GLFnCall;

typedef GLTypedVar GLArg;

// Parameter used in a function call.
typedef GLExpr GLParam;

typedef GLTypedVar GLField;

// Assignment to a struct field (property).
typedef struct {
    char* name;
    GLExpr* expr;
} GLProp;

typedef enum {
    glopAdd,
    glopSub,
    glopMul,
    glopDiv,
    glopEq,
    glopNeq,
    glopLeq,
    glopGeq,
    glopLt,
    glopGt,
    glopAnd,
    glopOr,
    glopBitAnd,
    glopBitOr,
    glopXor,
    glopShl,
    glopShr,
} GLBinaryOp;

typedef struct {
    GLBinaryOp op;
    GLExpr* left;
    GLExpr* right;
} GLBinaryExpr;

typedef struct {
    GLExpr* expr;
    char* member;
} GLMemberExpr;

typedef struct {
    GLExpr* expr;
    GLExpr* index;
} GLIndexExpr;

typedef enum {
    glopNeg,
    glopNot,
    glopFlip,
} GLUnaryOp;

typedef struct {
    GLUnaryOp op;
    GLExpr* expr;
} GLUnaryExpr;

typedef struct GLExpr {
    union {
        int32_t intLit;
        float floatLit;
        bool boolLit;
        GLVar var;
        GLFnCall fnCall;
        GLBinaryExpr binary;
        GLMemberExpr member;
        GLIndexExpr index;
        GLUnaryExpr unary;
    };
    GLExprKind kind;
} GLExpr;

typedef enum {
    glstVarDecl,
    glstExpr,
    glstAssign,
    glstReturn,
    glstIfStmt,
    glstForLoop,
} GLStmtKind;

typedef struct GLStmt GLStmt;

typedef struct GLVarDecl {
    GLTypedVar var;
    GLExpr expr;
} GLVarDecl;

typedef enum {
    glassNormal, // plain, normal assignment
    glassAdd,
    glassSub,
    glassMul,
    glassDiv,
} GLAssignOp;

typedef struct {
    GLAssignOp op;
    GLExpr target;
    GLExpr expr;
} GLAssign;

typedef GLExpr GLReturn;

typedef struct {
    GLExpr cond;
    Array stmts;
} GLIfStmt;

typedef struct {
    GLVarDecl decl;
    GLExpr cond;
    GLAssign step;
    Array stmts;
} GLForLoop;

typedef struct GLStmt {
    union {
        GLVarDecl varDecl;
        GLExpr expr;
        GLAssign assign;
        GLReturn returnStmt;
        GLIfStmt ifStmt;
        GLForLoop forLoop;
    };
    GLStmtKind kind;
} GLStmt;

typedef GLVarDecl GLConstant;

typedef GLTypedVar GLBuffer;

typedef struct {
    char* name;
    Array fields;
} GLStruct;

typedef struct GLFunction {
    char* name;
    Array args;
    GLType returnType;
    Array stmts;
} GLFunction;

typedef struct {
    // array of GLVarDecl
    Array constants;
    Array structs;
    Array buffers;
    Array functions;
} GLFile;

const char* glBinaryOpString(GLBinaryOp value);
const char* glUnaryOpString(GLUnaryOp value);
const char* glAssignOpString(GLAssignOp value);
