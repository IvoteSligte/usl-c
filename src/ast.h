#pragma once

#include "array.h"
#include <stdbool.h>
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
    exMember,
    exNegate,
} ExprKind;

typedef union Expr Expr;

typedef struct {
    ExprKind kind; // exInt
    int32_t value;
} IntExpr;

typedef struct {
    ExprKind kind; // exFloat
    float value;
} FloatExpr;

typedef struct {
    ExprKind kind; // exIdent
    Ident ident;
} IdentExpr;

typedef struct {
    ExprKind kind; // exFnCall
    Ident name;
    Array params;
} FnCall;

typedef enum {
    pUnnamed,
    pNamed,
} ParamKind;

typedef union Param Param;

typedef struct {
    ParamKind kind; // pUnnamed
    Expr* expr;
} UnnamedParam;

typedef struct {
    ParamKind kind; // pNamed
    Ident name;
    Expr* expr;
} NamedParam;

typedef union Param {
    UnnamedParam unnamed;
    NamedParam named;
} Param;

typedef enum {
    opAdd,
    opSub,
    opMul,
    opDiv,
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

typedef struct {
    ExprKind kind; // exMember
    Expr* expr;
    Ident member;
} MemberExpr;

typedef struct {
    ExprKind kind; // exNegate
    Expr* expr;
} Negate;

typedef union Expr {
    IntExpr intExpr;
    FloatExpr floatExpr;
    IdentExpr identExpr;
    FnCall fnCall;
    BinaryExpr binaryExpr;
    MemberExpr memberExpr;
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

typedef struct {
    TypeKind kind; // tyIdent
    Type* element;
    int32_t size;
} ArrayType;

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

typedef union Stmt Stmt;

typedef struct {
    StmtKind kind; // stVarDecl
    Ident name;
    Type type;
    Expr value;
} VarDecl;

typedef struct {
    StmtKind kind; // stExpr
    Expr expr;
} ExprStmt;

typedef struct {
    StmtKind kind; // stAssign
    Ident name;
    Expr value;
} Assign;

typedef struct {
    StmtKind kind; // stReturn
    Expr expr;
} Return;

typedef union Stmt {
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
    Type type;
} Field;

typedef struct {
    Ident name;
    Array fields;
} Struct;

typedef struct {
    bool exists;
    Type type;
} ReturnType;

typedef struct {
    Ident name;
    Type type;
} Arg;

typedef struct {
    Ident name;
    Array args;
    ReturnType returnType;
    Array stmts;
} Function;

typedef struct {
    Array imports;
    Array constants;
    Array uniforms;
    Array buffers;
    Array structs;
    Array functions;
    Function main;
} File;
