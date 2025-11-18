#include "../array.h"
#include "../ast.h"
#include "../glsl.h"
#include "../prim.h"
#include <assert.h>
#include <string.h>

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

// TODO: type check with _Generic?

#define genJoin(out, indent, type, array, delim) ({             \
    if ((array).size > 0) {                                     \
        gen##type(out, indent, *arr_first(type, (array)));      \
        for (size_t i = 1; i < (array).size; i++) {             \
            fputs(delim, out);                                  \
            gen##type(out, indent, *arr_get(type, (array), i)); \
        }                                                       \
    }                                                           \
})

void genIndent(FILE* out, size_t indent) {
    for (size_t i = 0; i < indent; i++) {
        fputc('\t', out);
    }
}

void genVectorName(FILE* out, size_t indent, const Prim* prim, int32_t dim) {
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
        printf("TYPE(%s)\n", type.name.name);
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

void genExpr(FILE* out, size_t indent, const Expr expr);
void genStmt(FILE* out, size_t indent, const Stmt stmt);

void genTypedVar(FILE* out, size_t indent, const TypedVar var) {
    int32_t dim = genType(out, var.type);
    fputc(' ', out);
    char* output;
    if (dim <= 1) {
        fputs(var.name.name, out);
    } else {
        fprintf(out, "%s[%i]", var.name.name, dim);
    }
}

void genParam(FILE* out, size_t indent, const Param param) {
    return genExpr(out, indent, *param.expr);
}

void genFnCall(FILE* out, size_t indent, const FnCall fnCall) {
    const Prim* prim;
    if ((prim = getPrim(fnCall.name.name)) != NULL) {
        // FIXME: map F(a, b, c) to vec3(a, b, c) and such (needs result type of expression)
        fprintf(out, "%s(", primScalarName(prim));
    } else {
        fprintf(out, "%s(", fnCall.name.name);
    }
    genJoin(out, indent, Param, fnCall.params, ", ");
    fputc(')', out);
}

void genProp(FILE* out, size_t indent, const Prop prop) {
    return genExpr(out, indent, *prop.expr);
}

void genConstruct(FILE* out, size_t indent, const Construct construct) {
    // FIXME: properly order properties
    fprintf(out, "%s(", construct.name.name);
    genJoin(out, indent, Prop, construct.props, ", ");
    fputc(')', out);
}

void genBinaryExpr(FILE* out, size_t indent, const BinaryExpr binaryExpr) {
    // TODO: put parens around expressions as-needed instead of always
    //     also in MemberExpr and IndexExpr
    fputc('(', out);
    genExpr(out, indent, *binaryExpr.left);
    fprintf(out, ") %s (", binaryOpString(binaryExpr.op));
    genExpr(out, indent, *binaryExpr.right);
    fputc(')', out);
}

void genMemberExpr(FILE* out, size_t indent, const MemberExpr member) {
    fputc('(', out);
    genExpr(out, indent, *member.expr);
    fprintf(out, ").%s", member.member.name);
}

void genIndexExpr(FILE* out, size_t indent, const IndexExpr* index) {
    // FIXME: flatten indices since the array type is flattened too
    fputc('(', out);
    genExpr(out, indent, *index->expr);
    fputs(")[", out);
    genExpr(out, indent, *index->index);
    fputc(']', out);
}

void genRepeat(FILE* out, size_t indent, const Repeat repeat) {
    // TODO: use loop when necessary, and replace with vecN(expr) or similar when possible
    fputs("repeat(", out);
    genExpr(out, indent, *repeat.expr);
    fputs(", ", out);
    fprintf(out, "%i", repeat.count);
    fputc(')', out);
}

void genUnaryExpr(FILE* out, size_t indent, const UnaryExpr unary) {
    fputs(unaryOpString(unary.op), out);
    fputc('(', out);
    genExpr(out, indent, *unary.expr);
    fputc(')', out);
}

void genExpr(FILE* out, size_t indent, const Expr expr) {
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
        genFnCall(out, indent, expr.fnCall);
        return;
    case exConstruct:
        genConstruct(out, indent, expr.construct);
        return;
    case exBinary:
        genBinaryExpr(out, indent, expr.binary);
        return;
    case exMember:
        genMemberExpr(out, indent, expr.member);
        return;
    case exIndex:
        genIndexExpr(out, indent, &expr.index);
        return;
    case exRepeat:
        genRepeat(out, indent, expr.repeat);
        return;
    case exUnary:
        genUnaryExpr(out, indent, expr.unary);
        return;
    }
    __builtin_unreachable();
}

void genPrim(FILE* out, size_t indent, const Prim prim) {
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

void genVarDecl(FILE* out, size_t indent, const VarDecl varDecl) {
    printf("VAR(%s)\n", varDecl.var.name.name);
    genTypedVar(out, indent, varDecl.var);
    if (varDecl.expr.kind != exNothing) {
        fputs(" = ", out);
        genExpr(out, indent, varDecl.expr);
    }
}

void genAssign(FILE* out, size_t indent, const Assign assign) {
    genExpr(out, indent, assign.target);
    fputc(' ', out);
    fputs(assignOpString(assign.op), out);
    fputc(' ', out);
    genExpr(out, indent, assign.expr);
}

void genReturn(FILE* out, size_t indent, const Return returnStmt) {
    fputs("return", out);
    if (returnStmt.expr.kind != exNothing) {
        fputc(' ', out);
        genExpr(out, indent, returnStmt.expr);
    }
}

void genStmts(FILE* out, size_t indent, const Array stmts) {
    genJoin(out, indent, Stmt, stmts, "");
}

void genIfStmt(FILE* out, size_t indent, const IfStmt ifStmt) {
    fputs("if (", out);
    genExpr(out, indent, ifStmt.cond);
    fputs(") {\n", out);
    genStmts(out, indent + 1, ifStmt.stmts);
    genIndent(out, indent);
    fputs("}", out);
}

void genForLoop(FILE* out, size_t indent, const ForLoop forLoop) {
    fputs("for (", out);
    genVarDecl(out, indent, forLoop.decl);
    fputs("; ", out);
    genExpr(out, indent, forLoop.cond);
    fputs("; ", out);
    genAssign(out, indent, forLoop.step);
    fputs(") {\n", out);
    genStmts(out, indent + 1, forLoop.stmts);
    genIndent(out, indent);
    fputs("}", out);
}

void genStmt(FILE* out, size_t indent, const Stmt stmt) {
    genIndent(out, indent);
    switch (stmt.kind) {
    case stVarDecl:
        genVarDecl(out, indent, stmt.varDecl);
        break;
    case stExpr:
        genExpr(out, indent, stmt.expr);
        break;
    case stAssign:
        genAssign(out, indent, stmt.assign);
        break;
    case stReturn:
        genReturn(out, indent, stmt.returnStmt);
        break;
    case stIfStmt:
        genIfStmt(out, indent, stmt.ifStmt);
        break;
    case stForLoop:
        genForLoop(out, indent, stmt.forLoop);
        break;
    default:
        __builtin_unreachable();
    }
    fputs(";\n", out);
}

void genImport(FILE* out, size_t indent, const Import import) {
    fputs("// <import>", out);
}

void genConstant(FILE* out, size_t indent, const Constant constant) {
    fputs("const ", out);
    genTypedVar(out, indent, constant.var);
    fputs(" = ", out);
    genExpr(out, indent, constant.expr);
    fputs(";\n", out);
}

void genBuffer(FILE* out, size_t indent, const Buffer buffer) {
    fprintf(out, "buffer %s_buffer_ {", buffer.var.name.name);
    genTypedVar(out, indent, buffer.var);
    fputs("};\n", out);
}

void genField(FILE* out, size_t indent, const Field field) {
    genIndent(out, 1);
    genTypedVar(out, indent, field);
    fputs(";\n", out);
}

void genStruct(FILE* out, size_t indent, const Struct struc) {
    fprintf(out, "struct %s {\n", struc.name.name);
    genJoin(out, 1, Field, struc.fields, "");
    fputs("};\n", out);
}

void genArg(FILE* out, size_t indent, const Arg arg) {
    genTypedVar(out, indent, arg);
}

void genFunction(FILE* out, size_t indent, const Function function) {
    assert(genType(out, function.returnType) <= 1);
    fputc(' ', out);
    fputs(function.name.name, out);
    fputc('(', out);
    genJoin(out, indent, Arg, function.args, ", ");
    fputs(") {\n", out);
    printf("FUNCTION(%s)\n", function.name.name);
    genStmts(out, indent + 1, function.stmts);
    printf("/FUNCTION(%s)\n", function.name.name);
    fputs("}\n", out);
}

char* glslGenFile(const File file) {
    char* outStr = NULL;
    size_t outSize = 0;
    FILE* out = open_memstream(&outStr, &outSize); // NOTE: POSIX-only
    size_t indent = 0;

    fputs("#version 430\n", out); // glsl version (minimum for compute shaders)

    genJoin(out, indent, Constant, file.constants.array, "\n");
    fputc('\n', out);
    genJoin(out, indent, Struct, file.structs.array, "\n");
    fputc('\n', out);
    genJoin(out, indent, Buffer, file.buffers.array, "\n");
    fputc('\n', out);
    genJoin(out, indent, Function, file.functions.array, "\n");
    fputc('\n', out);
    genFunction(out, indent, file.main);

    fclose(out);
    return outStr;
}
