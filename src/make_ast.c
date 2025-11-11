#include "alloc.h"
#include "ast.h"
#include <assert.h>

Ident mkIdent(Span span, char* name) {
    return (Ident) {
        .span = span,
        .name = name,
    };
}

Expr mkIntExpr(Span span, int32_t value) {
    return (Expr) {
        .span = span,
        .kind = exInt,
        .intLit = value,
    };
}

Expr mkFloatExpr(Span span, float value) {
    return (Expr) {
        .span = span,
        .kind = exFloat,
        .floatLit = value,
    };
}

Expr mkBoolExpr(Span span, bool value) {
    return (Expr) {
        .span = span,
        .kind = exBool,
        .boolLit = value,
    };
}

Expr mkVarExpr(Ident name) {
    return (Expr) {
        .span = name.span,
        .kind = exVar,
        .var = (Var) {
            .span = name.span,
            .name = name.name,
        },
    };
}

Expr mkFnCall(Span span, Ident name, Array params) {
    return (Expr) {
        .span = span,
        .kind = exFnCall,
        .fnCall = (FnCall) { .span = span, .name = name, .params = params },
    };
}

Expr mkArrayCall(Span span, Type type, Array exprs) {
    assert(type.dimensions.size > 0);
    return (Expr) {
        .span = span,
        .kind = exArrCall,
        .arrCall = (ArrayCall) { .span = span, .type = type, .exprs = exprs },
    };
}

Expr mkConstruct(Span span, Ident name, Array props) {
    return (Expr) {
        .span = span,
        .kind = exConstruct,
        .construct = (Construct) { .span = span, .name = name, .props = props },
    };
}

Param mkParam(Span span, Expr expr) {
    return (Param) {
        .span = span,
        .expr = alloc(expr),
    };
}

Prop mkProp(Span span, Ident name, Expr expr) {
    return (Prop) {
        .span = span,
        .name = name,
        .expr = alloc(expr),
    };
}

Expr mkBinaryExpr(Span span, BinaryOp op, Expr left, Expr right) {
    return (Expr) {
        .span = span,
        .kind = exBinary,
        .binary = (BinaryExpr) { .span = span, .op = op, .left = alloc(left), .right = alloc(right) },
    };
}

Expr mkMemberExpr(Span span, Expr expr, Ident member) {
    return (Expr) {
        .span = span,
        .kind = exMember,
        .member = (MemberExpr) { .span = span, .expr = alloc(expr), .member = member },
    };
}

Expr mkIndexExpr(Span span, Expr expr, Expr index) {
    return (Expr) {
        .span = span,
        .kind = exIndex,
        .index = (IndexExpr) { .span = span, .expr = alloc(expr), .index = alloc(index) },
    };
}

Expr mkUnaryExpr(Span span, UnaryOp op, Expr expr) {
    return (Expr) {
        .span = span,
        .kind = exUnary,
        .unary = (UnaryExpr) { .span = span, .op = op, .expr = alloc(expr) },
    };
}

Type mkNoType() {
    return (Type) {
        .span = NO_SPAN,
        .name = (Ident) { .span = NO_SPAN, .name = strdup(PRIM_NO_TYPE.name) },
        .dimensions = arr_empty,
    };
}

Type mkType(Span span, Ident name) {
    return (Type) { .span = span, .name = name, .dimensions = arr_empty };
}

Type mkArrayType(Span span, Ident name, Array dimensions) {
    return (Type) { .span = span, .name = name, .dimensions = dimensions };
}

TypedVar mkTypedVar(Span span, Ident name, Type type) {
    return (TypedVar) { .span = span, .name = name, type = type };
}

VarDecl mkVarDecl(Span span, TypedVar var, Expr expr) {
    return (VarDecl) { .span = span, .var = var, .expr = expr };
}

Stmt mkExprStmt(Span span, Expr expr) {
    return (Stmt) { .span = span, .kind = stExpr, .expr = expr };
}

Assign mkAssign(Span span, AssignOp op, Ident name, Expr expr) {
    return (Assign) { .span = span, .name = name, .op = op, .expr = expr };
}

Stmt mkEmptyReturn(Span span) {
    return (Stmt) {
        .span = span,
        .kind = stReturn,
        .returnStmt = (Return) {
            .span = span,
            .expr = (Expr) { .span = NO_SPAN, .kind = exNothing },
        },
    };
}

Stmt mkReturn(Span span, Expr expr) {
    return (Stmt) {
        .span = span,
        .kind = stReturn,
        .returnStmt = (Return) { .span = span, .expr = expr },
    };
}

Stmt mkIfStmt(Span span, Expr cond, Array stmts) {
    return (Stmt) {
        .span = span,
        .kind = stIfStmt,
        .ifStmt = (IfStmt) { .span = span, .cond = cond, .stmts = stmts }
    };
}

Stmt mkForLoop(Span span, VarDecl decl, Expr cond, Assign step, Array stmts) {
    return (Stmt) {
        .span = span,
        .kind = stForLoop,
        .forLoop = (ForLoop) {
            .span = span,
            .decl = decl,
            .cond = cond,
            .step = step,
            .stmts = stmts,
        }
    };
}

Import mkImport(Span span, Ident name) {
    return (Import) {
        .span = span,
        .name = name,
    };
}

Constant mkConstant(Span span, TypedVar var, Expr expr) {
    return (Constant) {
        .span = span,
        .var = var,
        .expr = expr,
    };
}

Uniform mkUniform(Span span, TypedVar var) {
    return (Uniform) { .span = span, .var = var };
}

Buffer mkBuffer(Span span, TypedVar var) {
    return (Buffer) { .span = span, .var = var };
}

Struct mkStruct(Span span, Ident name, Array fields) {
    return (Struct) {
        .span = span,
        .name = name,
        .fields = fields,
    };
}

Function mkFunction(Span span, Ident name, Array args, Type returnType, Array stmts) {
    return (Function) {
        .span = span,
        .name = name,
        .args = args,
        .returnType = returnType,
        .stmts = stmts,
    };
}

Imports mkImports(Span span, Array imports) {
    return (Imports) { .span = span, .array = imports };
}

Constants mkConstants(Span span, Array constants) {
    return (Constants) { .span = span, .array = constants };
}

Structs mkStructs(Span span, Array structs) {
    return (Structs) { .span = span, .array = structs };
}

Uniforms mkUniforms(Span span, Array uniforms) {
    return (Uniforms) { .span = span, .array = uniforms };
}

Buffers mkBuffers(Span span, Array buffers) {
    return (Buffers) { .span = span, .array = buffers };
}

Functions mkFunctions(Span span, Array functions) {
    return (Functions) { .span = span, .array = functions };
}

File mkFile(
    Imports imports,
    Constants constants,
    Structs structs,
    Uniforms uniforms,
    Buffers buffers,
    Functions functions,
    Function main) {
    return (File) {
        .imports = imports,
        .constants = constants,
        .structs = structs,
        .uniforms = uniforms,
        .buffers = buffers,
        .functions = functions,
        .main = main,
    };
}
