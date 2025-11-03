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
    // Owned string.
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

// Parameter with an optional name.
typedef struct Param {
    union {
        struct { };
        Ident name;
    };
    Expr* expr;
    bool named;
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

typedef struct Type {
    Ident name;
    // Array of int32_t
    // dimensions.size == 0 for a scalar
    Array dimensions;
} Type;

inline bool typeExists(Type type) {
    return type.name.name != NULL;
}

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
    Ident name;
    Expr value;
} Assign;

typedef struct {
    Expr expr;
} Return;

typedef struct Stmt {
    union {
        VarDecl varDecl;
        Expr expr;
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
    Ident name;
    Type type;
} Arg;

typedef struct {
    Ident name;
    Array args;
    // strdup(returnType.name.name, "") == 0 implies that there is no return type.
    // mkNoType() creates such a type.
    Type returnType;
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
