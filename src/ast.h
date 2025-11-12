#pragma once

#include "array.h"
#include "prim.h"
#include "span.h"
#include <stdbool.h>

// TODO: aliases as additional types beside structs, also allows M2=F[2][2], for example.
//     sidenote: should they be user-accessible?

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
    union {
        // Before name resolution.
        Ident name;
        // After name resolution. NULL on error.
        TypeDef def;
    };
    // Array of int32_t
    // dimensions.size == 0 for a scalar
    Array dimensions;
} Type;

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

typedef struct {
    Span span;
    union {
        // Before name resolution.
        char* name;
        // After name resolution. NULL on error.
        const TypedVar* decl;
    };
} Var;

typedef struct Expr Expr;

typedef struct Function Function;

// Pointer to a function definition.
// .raw == NULL indicates an invalid definition.
// Use isPrim to determine whether this is a .prim or .struc .
typedef union {
    // Raw pointer. Only use for checking validity.
    const void* raw;
    const Prim* prim;
    const Function* fn;
} FnDef;

typedef struct {
    Span span;
    union {
        // Before name resolution.
        Ident name;
        // After name resolution. NULL on error.
        FnDef def;
    };
    Array params;
} FnCall;

typedef TypedVar Arg;

// Parameter used in a function call.
typedef struct Param {
    Span span;
    // TODO: get rid of this union completely since it was only relevant for named parameters
    union {
        // Before name resolution.
        Ident name;
        // After name resolution. NULL on error.
        const Arg* arg;
    };
    Expr* expr;
} Param;

// Constructs a struct.
typedef struct {
    Span span;
    union {
        // Before name resolution.
        Ident name;
        // After name resolution. NULL on error.
        const Struct* struc;
    };
    Array props;
} Construct;

typedef TypedVar Field;

// Assignment to a struct field (property).
typedef struct Prop {
    Span span;
    union {
        // Before name resolution.
        Ident name;
        // After name resolution. NULL on error.
        const Field* field;
    };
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
    // Name resolution for .member is only done in the type checking stage,
    // since the type of .expr needs to be known to determine what .member
    // is a field of.
    Ident member;
} MemberExpr;

typedef struct {
    Span span;
    Expr* expr;
    // Name resolution for .member is only done in the type checking stage,
    // since the type of .expr needs to be known to determine what .member
    // is a field of.
    Expr* index;
} IndexExpr;

// 3#0.0 creates an array of 3 floats
typedef struct {
    Span span;
    int32_t count;
    Expr* expr;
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
    union {
        // Before name resolution.
        Ident name;
        // After name resolution. NULL on error.
        const TypedVar* var;
    };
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

typedef struct Uniform {
    Span span;
    TypedVar var;
} Uniform; // TODO: uniforms with default values?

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
    // strdup(returnType.name.name, "") == 0 implies that there is no return type.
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
} Uniforms;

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
    Uniforms uniforms;
    Buffers buffers;
    Functions functions;
    Function main;
} File;
