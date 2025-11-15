#pragma once

#include "array.h"
#include "prim.h"
#include "span.h"
#include <stdbool.h>

// TODO: functions should be differentiated based on signature (name + params) instead of
//     just the name

typedef struct {
    Span span;
    // Owned string.
    char* name;
} Ident;

typedef struct Struct Struct;

// Pointer to a type definition.
// .raw can be NULL to indicate error.
// Use isPrim to determine whether this is a .prim or .struc .
typedef union {
    // Raw pointer. Only use for validity checking.
    const void* raw;
    // Primitive type.
    const Prim* prim;
    const Struct* struc;
} TypeDef;

typedef struct Type {
    Span span;
    Ident name;
    // Pointer to the definition of this type.
    // TODO: get rid of this pointer (replace with index),
    // that way File.structs.array can be extended arbitrarily without breaking pointer connections
    TypeDef def;
    // Array of int32_t
    // dimensions.size == 0 for a scalar
    Array dimensions;
} Type;

// A SpanLess Type
typedef struct {
    TypeDef def;
    // Array of int32_t
    // dimensions.size == 0 for a scalar
    Array dimensions;
} SLType;

typedef struct {
    Span span;
    Ident name;
    Type type;
} TypedVar;

typedef enum {
    // expression that does nothing and has type PRIM_NO_TYPE
    exNothing,
    exInt,
    exFloat,
    exBool,
    exVar,
    exFnCall,
    exConstruct,
    exBinary,
    exMember,
    exIndex,
    exRepeat,
    exUnary,
} ExprKind;

typedef Ident Var;

typedef struct Expr Expr;

typedef struct Function Function;

typedef struct {
    Span span;
    Ident name;
    Array params;
} FnCall;

typedef TypedVar Arg;

// Parameter used in a function call.
typedef struct Param {
    Span span;
    Expr* expr;
} Param;

// Constructs a struct.
typedef struct {
    Span span;
    Ident name;
    Array props;
} Construct;

typedef TypedVar Field;

// Assignment to a struct field (property).
typedef struct Prop {
    Span span;
    Ident name;
    Expr* expr;
} Prop;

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
    opAnd,
    opOr,
    opBitAnd,
    opBitOr,
    opXor,
    opShl,
    opShr,
    // TODO: pow(a, b) == a**b
} BinaryOp;

const char* binaryOpString(BinaryOp value);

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
    Expr* index;
} IndexExpr;

// 3#0.0 creates an array of 3 floats
typedef struct {
    Span span;
    int32_t count;
    Expr* expr;
    // TODO: just make this a binary operator
} Repeat;

typedef enum {
    opNeg,
    opNot,
    opFlip,
} UnaryOp;

const char* unaryOpString(UnaryOp value);

typedef struct {
    Span span;
    UnaryOp op;
    Expr* expr;
} UnaryExpr;

typedef struct Expr {
    Span span;
    union {
        int32_t intLit;
        float floatLit;
        bool boolLit;
        Var var;
        FnCall fnCall;
        Construct construct;
        BinaryExpr binary;
        MemberExpr member;
        IndexExpr index;
        Repeat repeat;
        UnaryExpr unary;
    };
    ExprKind kind;
} Expr;

typedef enum {
    stVarDecl,
    stExpr,
    stAssign,
    stReturn,
    stIfStmt,
    stForLoop,
} StmtKind;

typedef struct Stmt Stmt;

typedef struct VarDecl {
    Span span;
    TypedVar var;
    Expr expr;
} VarDecl;

typedef enum {
    assNormal, // plain, normal assignment
    assAdd,
    assSub,
    assMul,
    assDiv,
} AssignOp;

const char* assignOpString(AssignOp value);

typedef struct {
    Span span;
    AssignOp op;
    Ident name; // TODO: this should be Expr once array element assignment and field assignment are implemented
    Expr expr;
} Assign; // TODO: &= |= ^= etc

typedef struct {
    Span span;
    // Return expression.
    // Can be Expr with exNothing to indicate return value.
    Expr expr;
} Return;

typedef struct {
    Span span;
    Expr cond;
    Array stmts;
} IfStmt; // TODO: elif cond {} or else if cond {}, else {},
//     or something like a mutually exclusive condition block
// match {
//     x == 1 { /* action 1 */ }
//     x == 3 { /* action 2 */ }
//     /* default action */
// }

typedef struct {
    Span span;
    VarDecl decl;
    Expr cond;
    Assign step;
    Array stmts;
} ForLoop;

typedef struct Stmt {
    Span span;
    union {
        VarDecl varDecl;
        Expr expr;
        Assign assign;
        Return returnStmt;
        IfStmt ifStmt;
        ForLoop forLoop;
    };
    StmtKind kind;
} Stmt;

typedef struct Import {
    Span span;
    Ident name;
} Import;

typedef struct Constant {
    Span span;
    TypedVar var;
    Expr expr;
} Constant;

typedef struct Buffer {
    Span span;
    TypedVar var;
} Buffer;

typedef struct Struct {
    Span span;
    Ident name;
    Array fields;
} Struct;

typedef struct Function {
    Span span;
    Ident name;
    Array args;
    // strdup(returnType.name.name, PRIM_NO_NAME.name) == 0 implies that there is no return type.
    // mkNoType() creates such a type.
    Type returnType;
    Array stmts;
} Function;

typedef struct {
    Span span;
    // NOTE: cannot modify array since that messes up pointers pointing to elements
    Array array;
} Imports;

typedef struct {
    Span span;
    Array array;
} Constants;

typedef struct {
    Span span;
    Array array;
} Structs;

typedef struct {
    Span span;
    Array array;
} Buffers;

typedef struct {
    Span span;
    Array array;
} Functions;

typedef struct {
    Imports imports;
    Constants constants;
    Structs structs;
    Buffers buffers;
    Functions functions;
    Function main;
} File;
