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
    exVar,
    exFnCall,
    exBinary,
    exMember,
    exNegate,
} ExprKind;

typedef struct Expr Expr;

typedef struct {
    Ident name;
    Array params;
} FnCall;

typedef enum {
    pUnnamed,
    pNamed,
} ParamKind;

typedef struct Param Param;

typedef struct {
    Expr* expr;
} UnnamedParam;

typedef struct {
    Ident name;
    Expr* expr;
} NamedParam;

typedef struct Param {
    union {
        UnnamedParam unnamed;
        NamedParam named;
    };
    ParamKind kind;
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
    BinaryOp op;
    Expr* left;
    Expr* right;
} BinaryExpr;

typedef struct {
    Expr* expr;
    Ident member;
} MemberExpr;

typedef struct {
    Expr* expr;
} Negate;

typedef struct Expr {
    union {
        int32_t intLit;
        float floatLit;
        Ident varName;
        FnCall fnCall;
        BinaryExpr binary;
        MemberExpr member;
        Negate negate;
    };
    ExprKind kind;
} Expr;

typedef enum {
    // A single-identifier type name
    tyName,
    // An array type
    tyArray,
} TypeKind;

typedef struct Type Type;

typedef struct {
    Type* element;
    int32_t size;
} ArrayType;

typedef struct Type {
    union {
        Ident name;
        ArrayType array;
    };
    TypeKind kind;
} Type;

typedef enum {
    stVarDecl,
    stExpr,
    stAssign,
    stReturn,
} StmtKind;

typedef struct Stmt Stmt;

typedef struct {
    Ident name;
    Type type;
    Expr value;
} VarDecl;

typedef struct {
    Expr expr;
} ExprStmt;

typedef struct {
    Ident name;
    Expr value;
} Assign;

typedef struct {
    Expr expr;
} Return;

typedef struct Stmt {
    union {
        VarDecl varDecl;
        ExprStmt expr;
        Assign assign;
        Return returnStmt;
    };
    StmtKind kind;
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
