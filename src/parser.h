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

} FunctionCall;

typedef struct {
    ExprKind kind; // exBinary
    int op;
    Expr* left;
    Expr* right;
} BinaryExpr;

typedef struct {
    ExprKind kind; // exNegate
    Expr* expr;
} Negate;

typedef union Expr {
    FunctionCall functionCall;
    BinaryExpr binaryExpr;
    Negate negate;
} Expr;

typedef union {

} Type;

typedef struct {
    String name;
} Import;

typedef struct {
    String name;
    Type type;
    Expr value;
} Constant;

typedef struct {
    String name;
    Type type;
} Uniform;

typedef struct {
    String name;
    Type type;
} Buffer;

typedef struct {
    String name;
    Array fields;
} Struct;

typedef struct {
    String name;
    String type;
} Field;

typedef struct {
    String name;
    Array args;
    Type returnType;
    Array stmts;
} Function;

typedef struct {
    String name;
    String type;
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
