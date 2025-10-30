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

Expr mkIntExpr(int32_t value);

typedef struct {
    ExprKind kind; // exFloat
    float value;
} FloatExpr;

Expr mkFloatExpr(float value);

typedef struct {
    ExprKind kind; // exIdent
    Ident ident;
} IdentExpr;

Expr mkIdentExpr(Ident ident);

typedef struct {
    ExprKind kind; // exFnCall
    Ident name;
    Array params;
} FnCall;

Expr mkFnCall(Ident name, Array params);

typedef enum {
    pUnnamed,
    pNamed,
} ParamKind;

typedef union Param Param;

typedef struct {
    ParamKind kind; // pUnnamed
    Expr* expr;
} UnnamedParam;

Param mkUnnamedParam(Expr expr);

typedef struct {
    ParamKind kind; // pNamed
    Ident name;
    Expr* expr;
} NamedParam;

Param mkNamedParam(Ident name, Expr expr);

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

Expr mkBinaryExpr(BinaryOp op, Expr left, Expr right);

typedef struct {
    ExprKind kind; // exMember
    Expr* expr;
    Ident member;
} MemberExpr;

Expr mkMemberExpr(Expr expr, Ident member);

typedef struct {
    ExprKind kind; // exNegate
    Expr* expr;
} Negate;

Expr mkNegate(Expr expr);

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

Type mkIdentType(Ident ident);

typedef struct {
    TypeKind kind; // tyIdent
    Type* element;
    int32_t size;
} ArrayType;

Type mkArrayType(Type element, int32_t size);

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

Stmt mkVarDecl(Ident name, Type type, Expr value);

typedef struct {
    StmtKind kind; // stExpr
    Expr expr;
} ExprStmt;

Stmt mkExprStmt(Expr expr);

typedef struct {
    StmtKind kind; // stAssign
    Ident name;
    Expr value;
} Assign;

Stmt mkAssign(Ident name, Expr value);

typedef struct {
    StmtKind kind; // stReturn
    Expr expr;
} Return;

Stmt mkReturn(Expr expr);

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
