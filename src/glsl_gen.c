#include "array.h"
#include "ast.h"
#include "format.h"
#include "glsl.h"
#include "string.h"
#include <assert.h>

// TODO: use pointers for everything

// TODO: type coersion (separate pass?)

// TODO: type check with _Generic?

#define genJoin(type, array, format) ({                        \
    char* output;                                              \
    if ((array).size == 0) {                                   \
        output = strdup("");                                   \
    } else {                                                   \
        output = gen##type(*arr_get(type, (array), 0));        \
        for (size_t i = 1; i < (array).size; i++) {            \
            char* str = gen##type(*arr_get(type, (array), i)); \
            char* fmt = strFormat(format, output, str);        \
            free(output);                                      \
            free(str);                                         \
            output = fmt;                                      \
        }                                                      \
    }                                                          \
    output;                                                    \
})

// Counts the number of occurrences of a char in a string.
size_t strCount(const char* str, char c) {
    size_t count = 0;
    for (; str[0] != '\0'; str++) {
        count += str[0] == c;
    }
    return count;
}

// Takes an owned string and indents every line.
// The original string is freed.
char* indent(char* lines) {
    // length of string + (tab count = number of lines) + '\0'
    char* output = malloc(strlen(lines) + (1 + strCount(lines, '\n')) + 1);
    size_t index = 0;

    char* dst = output;
    if (*lines != '\0') {
        *(dst++) = '\t';
    }
    for (const char* src = lines; *src != '\0'; src++) {
        *(dst++) = *src;
        if (*src == '\n') {
            *(dst++) = '\t';
        }
    }
    *dst = '\0';
    free(lines);
    return output;
}

const char* primScalarName(const Prim* prim) {
    assert(strlen(prim->name) == 1);
    switch (prim->name[0]) {
    case 'N': // subset of float
    case 'F':
        return "float";
    case 'I':
        return "int";
    case 'U':
        return "uint";
    case 'B':
        return "bool";
    default:
        __builtin_unreachable();
    }
}

char* primVectorName(const char* name, int32_t dim) {
    assert(strlen(name) == 1);
    assert(dim >= 2 && dim <= 4);
    switch (name[0]) {
    case 'N': // subset of float
    case 'F':
        return strFormat("vec%i", dim);
    case 'I':
        return strFormat("ivec%i", dim);
    case 'U':
        return strFormat("uvec%i", dim);
    case 'B':
        return strFormat("bvec%i", dim);
    default:
        __builtin_unreachable();
    }
}

int32_t flattenDimensions(const Array dimensions) {
    int32_t dim = 1;
    arr_iter(int32_t, dimensions, i, d, dim *= *d);
    return dim;
}

typedef struct {
    char* name;
    int32_t dim;
} GLSLType;

// Converts the given type to the simplest GLSL type possible.
// Examples: F[3] -> vec3, F[2][3] -> mat2x3, I[8] -> I[8], U[2][2][3] -> uvec3[4]
GLSLType toGLSLType(Type type) {
    if (!isPrim(type.def.raw)) {
        // can never simplify non-primitive types except for flattening array dimensions
        return (GLSLType) {
            .name = strdup(type.def.struc->name.name),
            .dim = flattenDimensions(type.dimensions)
        };
    }
    if (type.def.prim == &PRIM_NO_TYPE) {
        assert(type.dimensions.size == 0);
        return (GLSLType) { .name = strdup("void"), .dim = 0 };
    }
    const Prim* prim = type.def.prim;
    assert(strlen(prim->name) == 1);

    // matrix
    if (type.dimensions.size >= 2 && prim == &PRIM_FLOAT) {
        int32_t dim1 = *arr_get(int32_t, type.dimensions, type.dimensions.size - 2);
        int32_t dim2 = *arr_get(int32_t, type.dimensions, type.dimensions.size - 1);
        if ((dim1 >= 2 && dim1 <= 4) && (dim2 >= 2 && dim2 <= 4)) {
            return (GLSLType) {
                .name = strFormat("mat%dx%d", dim1, dim2),
                .dim = flattenDimensions((const Array) {
                    .size = type.dimensions.size - 2,
                    .data = type.dimensions.data,
                }),
            };
        }
    }
    // vector
    if (type.dimensions.size >= 1) {
        int32_t dim = *arr_get(int32_t, type.dimensions, type.dimensions.size - 1);
        if (dim >= 2 && dim <= 4) {
            return (GLSLType) {
                .name = primVectorName(prim->name, dim),
                .dim = flattenDimensions(arr_view(
                    int32_t, type.dimensions, 0, type.dimensions.size - 1)),
            };
        }
    }
    // scalar
    return (GLSLType) { .name = strdup(primScalarName(prim)), .dim = 0 };
}

char* genExpr(const Expr expr);
char* genStmt(const Stmt stmt);

char* genTypedVar(const TypedVar var) {
    GLSLType type = toGLSLType(var.type);
    assert(type.dim >= 0);
    char* output;
    if (type.dim <= 1) {
        output = strFormat("%s %s", type.name, var.name.name);
    } else {
        output = strFormat("%s %s[%i]", type.name, var.name.name, type.dim);
    }
    free(type.name);
    return output;
}

char* genParam(const Param param) {
    return genExpr(*param.expr);
}

char* genFnCall(const FnCall fnCall) {
    char* params = genJoin(Param, fnCall.params, "%s, %s");
    char* output;
    if (isPrim(fnCall.def.raw)) {
        // FIXME: map F(a, b, c) to vec3(a, b, c) and such (needs result type of expression)
        output = strFormat("%s(%s)", primScalarName(fnCall.def.prim), params);
    } else {
        output = strFormat("%s(%s)", fnCall.def.fn->name.name, params);
    }
    free(params);
    return output;
}

char* genProp(const Prop prop) {
    return genExpr(*prop.expr);
}

char* genConstruct(const Construct construct) {
    // FIXME: properly order properties
    char* params = genJoin(Prop, construct.props, "%s, %s");
    char* output = strFormat("%s(%s)", construct.struc->name.name, params);
    free(params);
    return output;
}

char* genBinaryExpr(const BinaryExpr binaryExpr) {
    // TODO: put parens around expressions as-needed instead of always
    //     also in IndexExpr
    const char* op = binaryOpString(binaryExpr.op);
    char* left = genExpr(*binaryExpr.left);
    char* right = genExpr(*binaryExpr.right);
    char* output = strFormat("(%s) %s (%s)", left, op, right);
    free(left);
    free(right);
    return output;
}

char* genMemberExpr(const MemberExpr member) {
    char* expr = genExpr(*member.expr);
    char* output = strFormat("%s.%s", expr, member.member.name);
    free(expr);
    return output;
}

char* genIndexExpr(const IndexExpr* index) {
    char* indexExpr = genExpr(*index->index);

    // FIXME: multiplying indices directly does not work,
    //     `arr U[4][3]; arr[2][1]` -> `arr[2 * 3 + 1]` would be correct
    //     this also breaks for arrays that are not fully flattened, for example
    //     matrices and arrays of vectors: F[3][3] -> mat3x3 cannot be indexed by a single value
    //     determining the correct flattening requires type info for the expression
    //     so either this needs to be done in check_type, or the AST needs to be fully type-annotated

    while (index->expr->kind == exIndex) {
        index = &index->expr->index;
        char* indexExpr2 = genExpr(*index->index);
        char* newIndexExpr = strFormat("(%s) * (%s)", indexExpr2, indexExpr);
        free(indexExpr);
        free(indexExpr2);
        indexExpr = newIndexExpr;
    }
    char* expr = genExpr(*index->expr);
    char* output = strFormat("%s[%s]", expr, indexExpr);
    free(expr);
    free(indexExpr);
    return output;
}

char* genRepeat(const Repeat repeat) {
    char* expr = genExpr(*repeat.expr);
    // TODO: use loop when necessary, and replace with vecN(expr) or similar when possible
    char* output = strFormat("repeat(%s, %i)", expr, repeat.count);
    free(expr);
    return output;
}

char* genUnaryExpr(const UnaryExpr unary) {
    char* expr = genExpr(*unary.expr);
    char* output = strFormat("%s(%s)", unaryOpString(unary.op), expr);
    free(expr);
    return output;
}

char* genExpr(const Expr expr) {
    switch (expr.kind) {
    case exNothing:
        __builtin_unreachable();
    case exInt:
        return strFormat("%i", expr.intLit);
    case exFloat:
        if (expr.floatLit == (long)expr.floatLit) {
            return strFormat("%ld.0", (long)expr.floatLit);
        } else {
            // strips the trailing .0 by default
            return strFormat("%.9g", expr.floatLit);
        }
    case exBool:
        return strdup(expr.boolLit ? "true" : "false");
    case exVar:
        return strdup(expr.var.decl->name.name);
    case exFnCall:
        return genFnCall(expr.fnCall);
    case exConstruct:
        return genConstruct(expr.construct);
    case exBinary:
        return genBinaryExpr(expr.binary);
    case exMember:
        return genMemberExpr(expr.member);
    case exIndex:
        return genIndexExpr(&expr.index);
    case exRepeat:
        return genRepeat(expr.repeat);
    case exUnary:
        return genUnaryExpr(expr.unary);
    }
    __builtin_unreachable();
}

bool isVec(Type type) {
    if (!isPrim(type.def.raw) || type.dimensions.size != 1) {
        return false;
    }
    int32_t dim = *arr_get(int32_t, type.dimensions, 0);
    return dim >= 2 && dim <= 4;
}

const char* genPrim(const Prim prim) {
    assert(strlen(prim.name) == 1);
    switch (prim.name[0]) {
    case 'N':
    case 'F':
        return "float";
    case 'I':
        return "int";
    case 'U':
        return "uint";
    case 'B':
        return "bool";
    }
    __builtin_unreachable();
}

char* genType(const Type type) {
    // all array types have been removed by the preprocessing step,
    // except those that convert to a single GLSL primitive name
    return toGLSLType(type).name;
}

char* genVarDecl(const VarDecl varDecl) {
    char* var = genTypedVar(varDecl.var);
    char* expr = genExpr(varDecl.expr);
    char* output = strFormat("%s = %s", var, expr);
    free(var);
    free(expr);
    return output;
}

char* genAssign(const Assign assign) {
    char* expr = genExpr(assign.expr);
    char* output = strFormat("%s %s %s", assign.var->name.name, assignOpString(assign.op), expr);
    free(expr);
    return output;
}

char* genReturn(const Return returnStmt) {
    if (returnStmt.expr.kind == exNothing) {
        return strdup("return");
    }
    char* expr = genExpr(returnStmt.expr);
    char* output = strFormat("return %s", expr);
    free(expr);
    return output;
}

char* genStmts(const Array stmts) {
    return genJoin(Stmt, stmts, "%s;\n%s");
}

char* genIfStmt(const IfStmt ifStmt) {
    char* cond = genExpr(ifStmt.cond);
    char* stmts = indent(genStmts(ifStmt.stmts));
    char* output = strFormat("if (%s) {\n%s;\n}", cond, stmts);
    free(cond);
    free(stmts);
    return output;
}

char* genForLoop(const ForLoop forLoop) {
    char* decl = genVarDecl(forLoop.decl);
    char* cond = genExpr(forLoop.cond);
    char* step = genAssign(forLoop.step);
    char* stmts = indent(genStmts(forLoop.stmts));
    char* output = strFormat("for (%s; %s; %s) {\n%s;\n}", decl, cond, step, stmts);
    free(decl);
    free(cond);
    free(step);
    free(stmts);
    return output;
}

char* genStmt(const Stmt stmt) {
    switch (stmt.kind) {
    case stVarDecl:
        return genVarDecl(stmt.varDecl);
    case stExpr:
        return genExpr(stmt.expr);
    case stAssign:
        return genAssign(stmt.assign);
    case stReturn:
        return genReturn(stmt.returnStmt);
    case stIfStmt:
        return genIfStmt(stmt.ifStmt);
    case stForLoop:
        return genForLoop(stmt.forLoop);
    }
}

char* genImport(const Import import) {
    return strFormat("// <import>");
}

char* genConstant(const Constant constant) {
    char* var = genTypedVar(constant.var);
    char* expr = genExpr(constant.expr);
    char* output = strFormat("const %s = %s;", var, expr);
    free(var);
    free(expr);
    return output;
}

char* genUniform(const Uniform uniform) {
    char* var = genTypedVar(uniform.var);
    char* output = strFormat("uniform %s;", var);
    free(var);
    return output;
}

char* genBuffer(const Buffer buffer) {
    char* var = genTypedVar(buffer.var);
    char* output = strFormat("buffer %s_buffer_ {\n\t%s;\n};", buffer.var.name.name, var);
    free(var);
    return output;
}

char* genField(const Field field) {
    return genTypedVar(field);
}

char* genStruct(const Struct struc) {
    char* fields = indent(genJoin(Field, struc.fields, "%s;\n%s"));
    char* output = strFormat("struct %s {\n%s;\n}", struc.name.name, fields);
    free(fields);
    return output;
}

char* genArg(const Arg arg) {
    return genTypedVar(arg);
}

char* genFunction(const Function function) {
    char* returnType = genType(function.returnType);
    char* args = genJoin(Arg, function.args, "%s, %s");
    char* stmts = indent(genStmts(function.stmts));
    char* output = strFormat(
        "%s %s(%s) {\n%s;\n}",
        returnType,
        function.name.name,
        args,
        stmts);
    free(returnType);
    free(args);
    free(stmts);
    return output;
}

char* glslGenFile(const Array auxStructs, const File file) {
    char* constants = genJoin(Constant, file.constants.array, "%s\n%s");
    char* structs = genJoin(Struct, file.structs.array, "%s\n\n%s");
    char* auxStructsS = genJoin(Struct, auxStructs, "%s\n\n%s"); // append to the other structs
    char* uniforms = genJoin(Uniform, file.uniforms.array, "%s\n\n%s");
    char* buffers = genJoin(Buffer, file.buffers.array, "%s\n\n%s");
    char* functions = genJoin(Function, file.functions.array, "%s\n\n%s");
    char* main = genFunction(file.main); // FIXME: weird char at end of main
    char* output = strFormat(
        "%s\n\n%s\n\n%s\n\n%s\n\n%s\n\n%s\n\n%s\n",
        constants, structs, auxStructsS, uniforms, buffers, functions, main);
    free(constants);
    free(structs);
    free(auxStructsS);
    free(uniforms);
    free(buffers);
    free(functions);
    free(main);
    return output;
}
