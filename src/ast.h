#pragma once

#include "array.h"
#include <stdint.h>

// mimics YYLTYPE
typedef struct {
    uint32_t firstLine;
    uint32_t firstColumn;
    uint32_t lastLine;
    uint32_t lastColumn;
} Span;

typedef struct {
    Span span;
    char* name;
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

IntExpr mkIntExpr(int32_t value);

typedef struct {
    ExprKind kind; // exFloat
    float value;
} FloatExpr;

FloatExpr mkFloatExpr(float value);

typedef struct {
    ExprKind kind; // exIdent
    Ident ident;
} IdentExpr;

IdentExpr mkIdentExpr(Ident ident);

typedef struct {
    ExprKind kind; // exFnCall
    Ident name;
    Array params;
} FnCall;

FnCall mkFnCall(Ident name, Array params);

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

BinaryExpr mkBinaryExpr(BinaryOp op, Expr* left, Expr* right);

typedef struct {
    ExprKind kind; // exNegate
    Expr* expr;
} Negate;

Negate mkNegate(Expr* expr);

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

IdentType mkIdentType(Ident ident);

typedef struct {
    TypeKind kind; // tyIdent
    Type* element;
    int32_t size;
} ArrayType;

ArrayType mkArrayType(Type* element, int32_t size);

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

VarDecl mkVarDecl(Ident name, Type type, Expr value);

typedef struct {
    StmtKind kind; // stExpr
    Expr expr;
} ExprStmt;

ExprStmt mkExprStmt(Expr expr);

typedef struct {
    StmtKind kind; // stAssign
    Ident name;
    Expr value;
} Assign;

Assign mkAssign(Ident name, Expr value);

typedef struct {
    StmtKind kind; // stReturn
    Expr expr;
} Return;

Return mkReturn(Expr expr);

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
    char* type;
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
