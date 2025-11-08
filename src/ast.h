#pragma once

#include "array.h"
#include "span.h"
#include <stdbool.h>

typedef struct {
    Span span;
    // Owned string.
    char* name;
} Ident;

extern const char* NAME_NO_TYPE;

typedef struct {
    const char* name;
} Prim;

extern const Prim PRIM_BOOL;
extern const Prim PRIM_INT;
extern const Prim PRIM_UINT;
extern const Prim PRIM_FLOAT;
extern const Prim PRIM_NORM;

// Checks if a pointer points directly to a PRIM_* declaration.
bool isPrim(const void* ptr);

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
    exInt,
    exFloat,
    exBool,
    exVar,
    exFnCall,
    exConstruct,
    exBinary,
    exMember,
    exNegate,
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
    // TODO: ^ (pow or xor?) & |, AND, OR, NOT, BIT INVERT (~ ?)
} BinaryOp;

char* binaryOpString(BinaryOp value);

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
} Negate;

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
        Negate negate;
    };
    ExprKind kind;
} Expr;

typedef enum {
    stVarDecl,
    stExpr,
    stAssign,
    stReturn,
    stForLoop,
} StmtKind;

typedef struct Stmt Stmt;

typedef struct VarDecl {
    Span span;
    TypedVar var;
    Expr expr;
} VarDecl;

typedef struct {
    Span span;
    union {
        // Before name resolution.
        Ident name;
        // After name resolution. NULL on error.
        const TypedVar* var;
    };
    Expr expr;
} Assign; // TODO: += -= *= /= &= |= ^= etc

typedef struct {
    Span span;
    Expr expr;
} Return;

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
