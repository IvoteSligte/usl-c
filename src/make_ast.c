#include "alloc.h"
#include "ast.h"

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

Expr mkVarExpr(Span span, Ident name) {
    return (Expr) {
        .span = span,
        .kind = exVar,
        .varName = name,
    };
}

Expr mkFnCall(Span span, Ident name, Array params) {
    return (Expr) {
        .span = span,
        .kind = exFnCall,
        .fnCall = (FnCall) { .name = name, .params = params },
    };
}

Param mkParam(Span span, Expr expr) {
    return (Param) {
        .span = span,
        .named = false,
        .expr = alloc(expr),
    };
}

Param mkNamedParam(Span span, Ident name, Expr expr) {
    return (Param) {
        .span = span,
        .named = true,
        .name = name,
        .expr = alloc(expr),
    };
}

Expr mkBinaryExpr(Span span, BinaryOp op, Expr left, Expr right) {
    return (Expr) {
        .span = span,
        .kind = exBinary,
        .binary = (BinaryExpr) { .op = op, .left = alloc(left), .right = alloc(right) },
    };
}

Expr mkMemberExpr(Span span, Expr expr, Ident member) {
    return (Expr) {
        .span = span,
        .kind = exMember,
        .member = (MemberExpr) { .expr = alloc(expr), .member = member },
    };
}

Expr mkNegate(Span span, Expr expr) {
    return (Expr) {
        .span = span,
        .kind = exNegate,
        .negate = (Negate) { .expr = alloc(expr) },
    };
}

Type mkNoType() {
    return (Type) {
        .span = NO_SPAN,
        .name = (Ident) { .name = strdup(NAME_NO_TYPE) },
        .dimensions = arr_empty,
    };
}

Type mkType(Span span, Ident name) {
    return (Type) {
        .span = span,
        .name = name,
        .dimensions = arr_empty,
    };
}

Type mkArrayType(Span span, Ident name, Array dimensions) {
    return (Type) {
        .span = span,
        .name = name,
        .dimensions = dimensions,
    };
}

VarDecl mkVarDecl(Span span, Ident name, Type type, Expr expr) {
    return (VarDecl) { .span = span, .name = name, .type = type, .expr = expr };
}

Stmt mkExprStmt(Span span, Expr expr) {
    return (Stmt) {
        .span = span,
        .kind = stExpr,
        .expr = expr,
    };
}

Assign mkAssign(Span span, Ident name, Expr expr) {
    return (Assign) { .name = name, .expr = expr };
}

Stmt mkReturn(Span span, Expr expr) {
    return (Stmt) {
        .span = span,
        .kind = stReturn,
        .returnStmt = (Return) { .expr = expr },
    };
}

Stmt mkForLoop(Span span, VarDecl decl, Expr cond, Assign step, Array stmts) {
    return (Stmt) {
        .span = span,
        .kind = stForLoop,
        .forLoop = (ForLoop) {
            .decl = decl,
            .cond = cond,
            .step = step,
            .stmts = stmts }
    };
}

Import mkImport(Span span, Ident name) {
    return (Import) {
        .span = span,
        .name = name,
    };
}

Constant mkConstant(Span span, Ident name, Type type, Expr expr) {
    return (Constant) {
        .span = span,
        .name = name,
        .type = type,
        .expr = expr,
    };
}

Uniform mkUniform(Span span, Ident name, Type type) {
    return (Uniform) {
        .span = span,
        .name = name,
        .type = type,
    };
}

Buffer mkBuffer(Span span, Ident name, Type type) {
    return (Buffer) {
        .span = span,
        .name = name,
        .type = type,
    };
}

Field mkField(Span span, Ident name, Type type) {
    return (Field) {
        .span = span,
        .name = name,
        .type = type,
    };
}

Struct mkStruct(Span span, Ident name, Array fields) {
    return (Struct) {
        .span = span,
        .name = name,
        .fields = fields,
    };
}

Arg mkArg(Span span, Ident name, Type type) {
    return (Arg) {
        .span = span,
        .name = name,
        .type = type,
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
