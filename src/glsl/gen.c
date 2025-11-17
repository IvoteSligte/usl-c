#include "../array.h"
#include "../ast.h"
#include "../format.h"
#include "../glsl.h"
#include "../prim.h"
#include <assert.h>
#include <string.h>

// TODO: switch to using open_memstream instead of creating a ton of strings

// TODO: type check with _Generic?

#define genJoin(out, type, array, delim) ({             \
    if ((array).size > 0) {                             \
        gen##type(out, *arr_first(type, (array)));      \
        for (size_t i = 1; i < (array).size; i++) {     \
            fputs(delim, out);                          \
            gen##type(out, *arr_get(type, (array), i)); \
        }                                               \
    }                                                   \
})

const char* primScalarName(const Prim* prim) {
    if (prim == &PRIM_NORM || prim == &PRIM_FLOAT) {
        return "float";
    }
    if (prim == &PRIM_INT) {
        return "int";
    }
    if (prim == &PRIM_UINT) {
        return "uint";
    }
    if (prim == &PRIM_BOOL) {
        return "bool";
    }
    __builtin_unreachable();
}

void genVectorName(FILE* out, const Prim* prim, int32_t dim) {
    assert(dim >= 2 && dim <= 4);
    if (prim == &PRIM_NORM || prim == &PRIM_FLOAT) {
        fprintf(out, "vec%i", dim);
    }
    if (prim == &PRIM_INT) {
        fprintf(out, "ivec%i", dim);
    }
    if (prim == &PRIM_UINT) {
        fprintf(out, "uvec%i", dim);
    }
    if (prim == &PRIM_BOOL) {
        fprintf(out, "bvec%i", dim);
    }
    __builtin_unreachable();
}

int32_t flattenDimensions(const Array dimensions) {
    int32_t dim = 1;
    arr_iter(int32_t, dimensions, i, d, dim *= *d);
    return dim;
}

// Converts the given type to the simplest GLSL type possible.
// Examples: F[3] -> vec3, F[2][3] -> mat2x3, I[8] -> I[8], U[2][2][3] -> uvec3[4]
// Writes the scalar type to OUT and returns the array dimensionality.
int32_t genType(FILE* out, Type type) {
    const Prim* prim = getPrim(type.name.name);
    if (prim == NULL) {
        // can never simplify non-primitive types except for flattening array dimensions
        fputs(type.name.name, out);
        return flattenDimensions(type.dimensions);
    }
    if (prim == &PRIM_NO_TYPE) {
        assert(type.dimensions.size == 0);
        fputs("void", out);
        return 0;
    }
    // TODO: integrate vectors and matrices into GLSL expression generation
    // // matrix
    // if (type.dimensions.size >= 2 && prim == &PRIM_FLOAT) {
    //     int32_t dim1 = *arr_get(int32_t, type.dimensions, type.dimensions.size - 2);
    //     int32_t dim2 = *arr_get(int32_t, type.dimensions, type.dimensions.size - 1);
    //     if ((dim1 >= 2 && dim1 <= 4) && (dim2 >= 2 && dim2 <= 4)) {
    //         fprintf(out, "mat%dx%d", dim1, dim2);
    //         return flattenDimensions(arr_view(int32_t, type.dimensions, 0, type.dimensions.size - 2));
    //     }
    // }
    // // vector
    // if (type.dimensions.size >= 1) {
    //     int32_t dim = *arr_get(int32_t, type.dimensions, type.dimensions.size - 1);
    //     if (dim >= 2 && dim <= 4) {
    //         genVectorName(out, prim, dim);
    //         return flattenDimensions(arr_view(int32_t, type.dimensions, 0, type.dimensions.size - 1));
    //     }
    // }
    // scalar
    fputs(primScalarName(prim), out);
    return flattenDimensions(type.dimensions);
}

void genExpr(FILE* out, const Expr expr);
void genStmt(FILE* out, const Stmt stmt);

void genTypedVar(FILE* out, const TypedVar var) {
    int32_t dim = genType(out, var.type);
    fputc(' ', out);
    char* output;
    if (dim <= 1) {
        fputs(var.name.name, out);
    } else {
        fprintf(out, "%s[%i]", var.name.name, dim);
    }
}

void genParam(FILE* out, const Param param) {
    return genExpr(out, *param.expr);
}

void genFnCall(FILE* out, const FnCall fnCall) {
    const Prim* prim;
    if ((prim = getPrim(fnCall.name.name)) != NULL) {
        // FIXME: map F(a, b, c) to vec3(a, b, c) and such (needs result type of expression)
        fprintf(out, "%s(", primScalarName(prim));
    } else {
        fprintf(out, "%s(", fnCall.name.name);
    }
    genJoin(out, Param, fnCall.params, ", ");
    fputc(')', out);
}

void genProp(FILE* out, const Prop prop) {
    return genExpr(out, *prop.expr);
}

void genConstruct(FILE* out, const Construct construct) {
    // FIXME: properly order properties
    fprintf(out, "%s(", construct.name.name);
    genJoin(out, Prop, construct.props, ", ");
    fputc(')', out);
}

void genBinaryExpr(FILE* out, const BinaryExpr binaryExpr) {
    // TODO: put parens around expressions as-needed instead of always
    //     also in MemberExpr and IndexExpr
    fputc('(', out);
    genExpr(out, *binaryExpr.left);
    fprintf(out, ") %s (", binaryOpString(binaryExpr.op));
    genExpr(out, *binaryExpr.right);
    fputc(')', out);
}

void genMemberExpr(FILE* out, const MemberExpr member) {
    fputc('(', out);
    genExpr(out, *member.expr);
    fprintf(out, ").%s", member.member.name);
}

void genIndexExpr(FILE* out, const IndexExpr* index) {
    // FIXME: flatten indices since the array type is flattened too
    fputc('(', out);
    genExpr(out, *index->expr);
    fputs(")[", out);
    genExpr(out, *index->index);
    fputc(']', out);
}

void genRepeat(FILE* out, const Repeat repeat) {
    // TODO: use loop when necessary, and replace with vecN(expr) or similar when possible
    fputs("repeat(", out);
    genExpr(out, *repeat.expr);
    fputs(", ", out);
    fprintf(out, "%i", repeat.count);
    fputc(')', out);
}

void genUnaryExpr(FILE* out, const UnaryExpr unary) {
    fputs(unaryOpString(unary.op), out);
    fputc('(', out);
    genExpr(out, *unary.expr);
    fputc(')', out);
}

void genExpr(FILE* out, const Expr expr) {
    switch (expr.kind) {
    case exNothing:
        __builtin_unreachable();
    case exInt:
        fprintf(out, "%i", expr.intLit);
        return;
    case exFloat:
        if (expr.floatLit == (long)expr.floatLit) {
            fprintf(out, "%ld.0", (long)expr.floatLit);
        } else {
            // strips the trailing .0 by default
            fprintf(out, "%.9g", expr.floatLit);
        }
        return;
    case exBool:
        fputs(expr.boolLit ? "true" : "false", out);
        return;
    case exVar:
        fputs(expr.var.name, out);
        return;
    case exFnCall:
        genFnCall(out, expr.fnCall);
        return;
    case exConstruct:
        genConstruct(out, expr.construct);
        return;
    case exBinary:
        genBinaryExpr(out, expr.binary);
        return;
    case exMember:
        genMemberExpr(out, expr.member);
        return;
    case exIndex:
        genIndexExpr(out, &expr.index);
        return;
    case exRepeat:
        genRepeat(out, expr.repeat);
        return;
    case exUnary:
        genUnaryExpr(out, expr.unary);
        return;
    }
    __builtin_unreachable();
}

void genPrim(FILE* out, const Prim prim) {
    assert(strlen(prim.name) == 1);
    switch (prim.name[0]) {
    case 'N':
    case 'F':
        fputs("float", out);
        return;
    case 'I':
        fputs("int", out);
        return;
    case 'U':
        fputs("uint", out);
        return;
    case 'B':
        fputs("bool", out);
        return;
    }
    __builtin_unreachable();
}

void genVarDecl(FILE* out, const VarDecl varDecl) {
    genTypedVar(out, varDecl.var);
    fputs(" = ", out);
    genExpr(out, varDecl.expr);
}

void genAssign(FILE* out, const Assign assign) {
    fputs(assign.name.name, out);
    fputs(assignOpString(assign.op), out);
    genExpr(out, assign.expr);
}

void genReturn(FILE* out, const Return returnStmt) {
    fputs("return", out);
    if (returnStmt.expr.kind != exNothing) {
        fputc(' ', out);
        genExpr(out, returnStmt.expr);
    }
}

void genStmts(FILE* out, const Array stmts) {
    genJoin(out, Stmt, stmts, ";");
}

void genIfStmt(FILE* out, const IfStmt ifStmt) {
    fputs("if (", out);
    genExpr(out, ifStmt.cond);
    fputs(") {", out);
    genStmts(out, ifStmt.stmts);
    fputs(";}", out);
}

void genForLoop(FILE* out, const ForLoop forLoop) {
    fputs("for (", out);
    genVarDecl(out, forLoop.decl);
    fputs("; ", out);
    genExpr(out, forLoop.cond);
    fputs("; ", out);
    genAssign(out, forLoop.step);
    fputs(") {", out);
    genStmts(out, forLoop.stmts);
    fputs(";}", out);
}

void genStmt(FILE* out, const Stmt stmt) {
    switch (stmt.kind) {
    case stVarDecl:
        genVarDecl(out, stmt.varDecl);
        return;
    case stExpr:
        genExpr(out, stmt.expr);
        return;
    case stAssign:
        genAssign(out, stmt.assign);
        return;
    case stReturn:
        genReturn(out, stmt.returnStmt);
        return;
    case stIfStmt:
        genIfStmt(out, stmt.ifStmt);
        return;
    case stForLoop:
        genForLoop(out, stmt.forLoop);
        return;
    }
}

void genImport(FILE* out, const Import import) {
    fputs("// <import>", out);
}

void genConstant(FILE* out, const Constant constant) {
    fputs("const ", out);
    genTypedVar(out, constant.var);
    fputs(" = ", out);
    genExpr(out, constant.expr);
    fputc(';', out);
}

void genBuffer(FILE* out, const Buffer buffer) {
    fprintf(out, "buffer %s_buffer_ {", buffer.var.name.name);
    genTypedVar(out, buffer.var);
    fputs("};", out);
}

void genField(FILE* out, const Field field) {
    genTypedVar(out, field);
    fputc(';', out);
}

void genStruct(FILE* out, const Struct struc) {
    fprintf(out, "struct %s {", struc.name.name);
    genJoin(out, Field, struc.fields, "");
    fputs("};", out);
}

void genArg(FILE* out, const Arg arg) {
    genTypedVar(out, arg);
}

void genFunction(FILE* out, const Function function) {
    assert(genType(out, function.returnType) <= 1);
    fputs(function.name.name, out);
    fputc('(', out);
    genJoin(out, Arg, function.args, ", ");
    fputs(") {", out);
    genStmts(out, function.stmts);
    fputs(";}", out);
}

char* glslGenFile(const File file) {
    char* outStr = NULL;
    size_t outSize = 0;
    FILE* out = open_memstream(&outStr, &outSize);

    genJoin(out, Constant, file.constants.array, "");
    genJoin(out, Struct, file.structs.array, "");
    genJoin(out, Buffer, file.buffers.array, "");
    genJoin(out, Function, file.functions.array, "");
    genFunction(out, file.main); // FIXME: weird char at end of main
    fclose(out);
    return outStr;
}
