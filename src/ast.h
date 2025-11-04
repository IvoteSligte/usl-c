#pragma once

#include "array.h"
#include <stdbool.h>
#include <stdint.h>

// Position in a file.
typedef struct {
    uint32_t line;
    uint32_t column;
} Position;

// NOTE: names are important:
//     see https://www.gnu.org/software/bison/manual/html_node/User-Defined-Location-Type.html
typedef struct {
    Position begin;
    Position end;
} Span;

inline Span joinSpans(Span left, Span right) {
    return (Span) {
        .begin = left.begin,
        .end = right.end,
    };
}

#define NO_SPAN ((Span) {                \
    .begin = { .line = 0, .column = 0 }, \
    .end = { .line = 0, .column = 0 },   \
})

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
    Span span;
    Ident name;
    Array params;
} FnCall;

// Parameter with an optional name.
typedef struct Param {
    Span span;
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
    Span span;
    BinaryOp op;
    Expr* left;
    Expr* right;
} BinaryExpr;

typedef struct {
    Span span;
    Expr* expr;
    Ident member;
} MemberExpr;

typedef struct {
    Span span;
    Expr* expr;
} Negate;

typedef struct Expr {
    Span span;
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
    Span span;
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
    Span span;
    Ident name;
    Type type;
    Expr value;
} VarDecl;

typedef struct {
    Span span;
    Ident name;
    Expr value;
} Assign;

typedef struct {
    Span span;
    Expr expr;
} Return;

typedef struct Stmt {
    Span span;
    union {
        VarDecl varDecl;
        Expr expr;
        Assign assign;
        Return returnStmt;
    };
    StmtKind kind;
} Stmt;

typedef struct {
    Span span;
    Ident name;
} Import;

typedef struct {
    Span span;
    Ident name;
    Type type;
    Expr value;
} Constant;

typedef struct {
    Span span;
    Ident name;
    Type type;
} Uniform;

typedef struct {
    Span span;
    Ident name;
    Type type;
} Buffer;

typedef struct {
    Span span;
    Ident name;
    Type type;
} Field;

typedef struct {
    Span span;
    Ident name;
    Array fields;
} Struct;

typedef struct {
    Span span;
    Ident name;
    Type type;
} Arg;

typedef struct {
    Span span;
    Ident name;
    Array args;
    // strdup(returnType.name.name, "") == 0 implies that there is no return type.
    // mkNoType() creates such a type.
    Type returnType;
    Array stmts;
} Function;

// TODO: spans for each of imports, constants, uniforms
// probably in a struct Imports, Constants, ...
typedef struct {
    Array imports;
    Array constants;
    Array structs;
    Array uniforms;
    Array buffers;
    Array functions;
    Function main;
} File;
