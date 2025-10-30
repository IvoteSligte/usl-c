#pragma once
#include "array.h"
#include <stdint.h>

typedef char* String;

typedef struct {
    uint32_t firstLine;
    uint32_t firstColumn;
    uint32_t lastLine;
    uint32_t lastColumn;
} Span;

typedef struct {
    Span span;
    String name;
} Ident;

typedef enum {
    exInt,
    exFloat,
    exIdent,
    exFnCall,
    exBinary,
    exNegate,
} ExprKind;

typedef union Expr Expr;

typedef struct {
    ExprKind kind; // exInt
    int32_t value;
} IntExpr;

IntExpr mkIntExpr(int32_t value)
{
    return (IntExpr) { .kind = exInt, .value = value };
}

typedef struct {
    ExprKind kind; // exFloat
    float value;
} FloatExpr;

FloatExpr mkFloatExpr(float value)
{
    return (FloatExpr) { .kind = exFloat, .value = value };
}

typedef struct {
    ExprKind kind; // exIdent
    Ident ident;
} IdentExpr;

IdentExpr mkIdentExpr(Ident ident)
{
    return (IdentExpr) { .kind = exIdent, .ident = ident };
}

typedef struct {
    ExprKind kind; // exFnCall
    Ident name;
    Array params;
} FnCall;

FnCall mkFnCall(Ident name, Array params)
{
    return (FnCall) { .kind = exFnCall, .name = name, .params = params };
}

typedef enum {
    opPlus,
    opMinus,
    opStar,
    opSlash,
    opEq,
    opNeq,
    opLeq,
    opGeq,
    opLt,
    opGt,
} BinaryOp;

typedef struct {
    ExprKind kind; // exBinary
    BinaryOp op;
    Expr* left;
    Expr* right;
} BinaryExpr;

BinaryExpr mkBinaryExpr(BinaryOp op, Expr* left, Expr* right)
{
    return (BinaryExpr) { .kind = exBinary, .op = op, .left = left, .right = right };
}

typedef struct {
    ExprKind kind; // exNegate
    Expr* expr;
} Negate;

Negate mkNegate(Expr* expr)
{
    return (Negate) { .kind = exNegate, .expr = expr };
}

typedef union Expr {
    IntExpr intExpr;
    FloatExpr floatExpr;
    IdentExpr identExpr;
    FnCall functionCall;
    BinaryExpr binaryExpr;
    Negate negate;
} Expr;

typedef enum {
    tyIdent,
    tyArray,
} TypeKind;

typedef union Type Type;

typedef struct {
    TypeKind kind; // tyIdent
    Ident ident;
} IdentType;

IdentType mkIdentType(Ident ident)
{
    return (IdentType) { .kind = tyIdent, .ident = ident };
}

typedef struct {
    TypeKind kind; // tyIdent
    Type* element;
    int32_t size;
} ArrayType;

ArrayType mkArrayType(Type* element, int32_t size)
{
    return (ArrayType) { .kind = tyArray, .element = element, .size = size };
}

typedef union Type {
    IdentType ident;
    ArrayType array;
} Type;

typedef enum {
    stVarDecl,
    stExpr,
    stAssign,
    stReturn,
} StmtKind;

typedef struct {
    StmtKind kind; // stVarDecl
    Ident name;
    Type type;
    Expr value;
} VarDecl;

VarDecl mkVarDecl(Ident name, Type type, Expr value)
{
    return (VarDecl) { .kind = stVarDecl, .name = name, .type = type, .value = value };
}

typedef struct {
    StmtKind kind; // stExpr
    Expr expr;
} ExprStmt;

ExprStmt mkExprStmt(Expr expr)
{
    return (ExprStmt) { .kind = stExpr, .expr = expr };
}

typedef struct {
    StmtKind kind; // stAssign
    Ident name;
    Expr value;
} Assign;

Assign mkAssign(Ident name, Expr value)
{
    return (Assign) { .kind = stAssign, .name = name, .value = value };
}

typedef struct {
    StmtKind kind; // stReturn
    Expr expr;
} Return;

Return mkReturn(Expr expr)
{
    return (Return) { .kind = stReturn, .expr = expr };
}

typedef union {
    VarDecl varDecl;
    ExprStmt expr;
    Assign assign;
    Return returnStmt;
} Stmt;

typedef struct {
    Ident name;
} Import;

typedef struct {
    Ident name;
    Type type;
    Expr value;
} Constant;

typedef struct {
    Ident name;
    Type type;
} Uniform;

typedef struct {
    Ident name;
    Type type;
} Buffer;

typedef struct {
    Ident name;
    Array fields;
} Struct;

typedef struct {
    Ident name;
    String type;
} Field;

typedef struct {
    Ident name;
    Array args;
    Type returnType;
    Array stmts;
} Function;

typedef struct {
    Ident name;
    Type type;
} Arg;

typedef struct {
    Array imports;
    Array constants;
    Array uniforms;
    Array buffers;
    Array structs;
    Array functions;
    Function main;
} File;
