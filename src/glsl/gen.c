#include "../array.h"
#include "../glsl.h"
#include "./ast.h"
#include <assert.h>
#include <string.h>

// TODO: type check with _Generic?

#define genJoin(out, indent, type, array, delim) ({                 \
    if ((array).size > 0) {                                         \
        gen##type(out, indent, *arr_first(GL##type, (array)));      \
        for (size_t i = 1; i < (array).size; i++) {                 \
            fputs(delim, out);                                      \
            gen##type(out, indent, *arr_get(GL##type, (array), i)); \
        }                                                           \
    }                                                               \
})

void genIndent(FILE* out, size_t indent) {
    for (size_t i = 0; i < indent; i++) {
        fputc('\t', out);
    }
}

void genExpr(FILE* out, size_t indent, const GLExpr expr);
void genStmt(FILE* out, size_t indent, const GLStmt stmt);

void genTypedVar(FILE* out, size_t indent, const GLTypedVar var) {
    fputs(var.type.name, out);
    fputc(' ', out);
    char* output;
    if (var.type.dimension <= 1) {
        fputs(var.name, out);
    } else {
        fprintf(out, "%s[%i]", var.name, var.type.dimension);
    }
}

void genParam(FILE* out, size_t indent, const GLParam param) {
    assert(param.kind != glexNothing);
    genExpr(out, indent, param);
}

void genFnCall(FILE* out, size_t indent, const GLFnCall fnCall) {
    fprintf(out, "%s(", fnCall.name);
    genJoin(out, indent, Param, fnCall.params, ", ");
    fputc(')', out);
}

void genProp(FILE* out, size_t indent, const GLProp prop) {
    assert(prop.expr != glexNothing);
    genExpr(out, indent, *prop.expr);
}

// TODO: take precedence and associativity into account
bool needsParen(const GLExpr expr) {
    if (expr.kind == glexBinary) {
        return true;
    } else if (expr.kind == glexUnary) {
        return true;
    } else {
        return false;
    }
}

// Generates an expression, with parentheses added as-needed.
void genExprParen(FILE* out, size_t indent, const GLExpr expr) {
    if (needsParen(expr)) {
        fputc('(', out);
        genExpr(out, indent, expr);
        fputc(')', out);
    } else {
        genExpr(out, indent, expr);
    }
}

void genBinaryExpr(FILE* out, size_t indent, const GLBinaryExpr binaryExpr) {
    assert(binaryExpr.left->kind != glexNothing);
    assert(binaryExpr.right->kind != glexNothing);

    genExprParen(out, indent, *binaryExpr.left);
    fprintf(out, " %s ", glBinaryOpString(binaryExpr.op));
    genExprParen(out, indent, *binaryExpr.right);
}

void genMemberExpr(FILE* out, size_t indent, const GLMemberExpr member) {
    assert(member.expr->kind != glexNothing);

    genExprParen(out, indent, *member.expr);
    fprintf(out, ".%s", member.member);
}

void genIndexExpr(FILE* out, size_t indent, const GLIndexExpr index) {
    assert(index.expr->kind != glexNothing);
    assert(index.index->kind != glexNothing);

    genExprParen(out, indent, *index.expr);
    fputc('[', out);
    genExpr(out, indent, *index.index);
    fputc(']', out);
}

void genUnaryExpr(FILE* out, size_t indent, const GLUnaryExpr unary) {
    assert(unary.expr->kind != glexNothing);

    fputs(glUnaryOpString(unary.op), out);
    genExprParen(out, indent, *unary.expr);
}

void genExpr(FILE* out, size_t indent, const GLExpr expr) {
    switch (expr.kind) {
    case glexNothing:
        __builtin_unreachable();
    case glexInt:
        fprintf(out, "%i", expr.intLit);
        return;
    case glexFloat:
        if (expr.floatLit == (long)expr.floatLit) {
            fprintf(out, "%ld.0", (long)expr.floatLit);
        } else {
            // strips the trailing .0 by default
            fprintf(out, "%.9g", expr.floatLit);
        }
        return;
    case glexBool:
        fputs(expr.boolLit ? "true" : "false", out);
        return;
    case glexVar:
        fputs(expr.var, out);
        return;
    case glexFnCall:
        genFnCall(out, indent, expr.fnCall);
        return;
    case glexBinary:
        genBinaryExpr(out, indent, expr.binary);
        return;
    case glexMember:
        genMemberExpr(out, indent, expr.member);
        return;
    case glexIndex:
        genIndexExpr(out, indent, expr.index);
        return;
    case glexUnary:
        genUnaryExpr(out, indent, expr.unary);
        return;
    }
    __builtin_unreachable();
}

void genVarDecl(FILE* out, size_t indent, const GLVarDecl varDecl) {
    genTypedVar(out, indent, varDecl.var);
    if (varDecl.expr.kind != glexNothing) {
        fputs(" = ", out);
        genExpr(out, indent, varDecl.expr);
    }
}

void genAssign(FILE* out, size_t indent, const GLAssign assign) {
    assert(assign.target.kind != glexNothing);
    genExpr(out, indent, assign.target);
    fputc(' ', out);
    fputs(glAssignOpString(assign.op), out);
    fputc(' ', out);
    assert(assign.expr.kind != glexNothing);
    genExpr(out, indent, assign.expr);
}

void genReturn(FILE* out, size_t indent, const GLReturn returnStmt) {
    fputs("return", out);
    if (returnStmt.kind != glexNothing) {
        fputc(' ', out);
        genExpr(out, indent, returnStmt);
    }
}

void genStmts(FILE* out, size_t indent, const Array stmts) {
    genJoin(out, indent, Stmt, stmts, "");
}

void genIfStmt(FILE* out, size_t indent, const GLIfStmt ifStmt) {
    fputs("if (", out);
    assert(ifStmt.cond.kind != glexNothing);
    genExpr(out, indent, ifStmt.cond);
    fputs(") {\n", out);
    genStmts(out, indent + 1, ifStmt.stmts);
    genIndent(out, indent);
    fputs("}", out);
}

void genForLoop(FILE* out, size_t indent, const GLForLoop forLoop) {
    fputs("for (", out);
    genVarDecl(out, indent, forLoop.decl);
    fputs("; ", out);
    assert(forLoop.cond.kind != glexNothing);
    genExpr(out, indent, forLoop.cond);
    fputs("; ", out);
    genAssign(out, indent, forLoop.step);
    fputs(") {\n", out);
    genStmts(out, indent + 1, forLoop.stmts);
    genIndent(out, indent);
    fputs("}", out);
}

void genStmt(FILE* out, size_t indent, const GLStmt stmt) {
    genIndent(out, indent);
    switch (stmt.kind) {
    case glstVarDecl:
        genVarDecl(out, indent, stmt.varDecl);
        break;
    case glstExpr:
        assert(stmt.expr.kind != glexNothing);
        genExpr(out, indent, stmt.expr);
        break;
    case glstAssign:
        genAssign(out, indent, stmt.assign);
        break;
    case glstReturn:
        genReturn(out, indent, stmt.returnStmt);
        break;
    case glstIfStmt:
        genIfStmt(out, indent, stmt.ifStmt);
        break;
    case glstForLoop:
        genForLoop(out, indent, stmt.forLoop);
        break;
    default:
        __builtin_unreachable();
    }
    fputs(";\n", out);
}

void genConstant(FILE* out, size_t indent, const GLConstant constant) {
    fputs("const ", out);
    genTypedVar(out, indent, constant.var);
    fputs(" = ", out);
    assert(constant.expr.kind != glexNothing);
    genExpr(out, indent, constant.expr);
    fputs(";\n", out);
}

void genBuffer(FILE* out, size_t indent, const GLBuffer buffer) {
    fprintf(out, "buffer %s_buffer_ {\n", buffer.name);
    genIndent(out, 1);
    genTypedVar(out, indent, buffer);
    fputs(";\n};\n", out);
}

void genField(FILE* out, size_t indent, const GLField field) {
    genIndent(out, 1);
    genTypedVar(out, indent, field);
    fputs(";\n", out);
}

void genStruct(FILE* out, size_t indent, const GLStruct struc) {
    fprintf(out, "struct %s {\n", struc.name);
    genJoin(out, 1, Field, struc.fields, "");
    fputs("};\n", out);
}

void genArg(FILE* out, size_t indent, const GLArg arg) {
    genTypedVar(out, indent, arg);
}

void genFunction(FILE* out, size_t indent, const GLFunction function) {
    assert(function.returnType.dimension <= 1);
    fputs(function.returnType.name, out);
    fputc(' ', out);
    fputs(function.name, out);
    fputc('(', out);
    genJoin(out, indent, Arg, function.args, ", ");
    fputs(") {\n", out);
    genStmts(out, indent + 1, function.stmts);
    fputs("}\n", out);
}

char* glslGenFile(const GLFile file) {
    char* outStr = NULL;
    size_t outSize = 0;
    FILE* out = open_memstream(&outStr, &outSize); // NOTE: POSIX-only
    size_t indent = 0;

    fputs("#version 430\n", out); // glsl version (minimum for compute shaders)

    genJoin(out, indent, Constant, file.constants, "\n");
    fputc('\n', out);
    genJoin(out, indent, Struct, file.structs, "\n");
    fputc('\n', out);
    genJoin(out, indent, Buffer, file.buffers, "\n");
    fputc('\n', out);
    genJoin(out, indent, Function, file.functions, "\n");
    fputc('\n', out);
    fclose(out);
    return outStr;
}
