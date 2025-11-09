#include "array.h"
#include "ast.h"
#include "format.h"
#include "glsl.h"
#include "string.h"
#include <assert.h>

// TODO: type coersion (separate pass?)

// TODO: type check with _Generic?

#define glslJoin(name, type, array, format) ({                    \
    char* output;                                                 \
    if ((array).size == 0) {                                      \
        output = strdup("");                                      \
    } else {                                                      \
        output = name##ToGLSL(*arr_get(type, (array), 0));        \
        for (size_t i = 1; i < (array).size; i++) {               \
            char* str = name##ToGLSL(*arr_get(type, (array), i)); \
            char* fmt = strFormat(format, output, str);           \
            free(output);                                         \
            free(str);                                            \
            output = fmt;                                         \
        }                                                         \
    }                                                             \
    output;                                                       \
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

const char* binaryOpToGLSL(const BinaryOp binaryOp) {
    switch (binaryOp) {
    case opAdd:
        return "+";
    case opSub:
        return "-";
    case opMul:
        return "*";
    case opDiv:
        return "/";
    case opEq:
        return "==";
    case opNeq:
        return "!=";
    case opLeq:
        return "<=";
    case opGeq:
        return ">=";
    case opLt:
        return "<";
    case opGt:
        return ">";
    }
}

const char* primScalarName(const char* name) {
    assert(strlen(name) == 1);
    switch (name[0]) {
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
        printf("DIM(%zu)\n", type.dimensions.size);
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
    return (GLSLType) { .name = strdup(primScalarName(prim->name)), .dim = 0 };
}

char* typedVarToGLSL(const TypedVar var) {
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

char* paramToGLSL(const Param param) {
    return exprToGLSL(*param.expr);
}

char* fnCallToGLSL(const FnCall fnCall) {
    char* params = glslJoin(param, Param, fnCall.params, "%s, %s");
    char* output = strFormat("%s(%s)", fnCall.name.name, params);
    free(params);
    return output;
}

char* propToGLSL(const Prop prop) {
    return exprToGLSL(*prop.expr);
}

char* constructToGLSL(const Construct construct) {
    // FIXME: properly order properties
    char* params = glslJoin(prop, Prop, construct.props, "%s, %s");
    char* output = strFormat("%s(%s)", construct.struc->name, params);
    free(params);
    return output;
}

char* binaryExprToGLSL(const BinaryExpr binaryExpr) {
    const char* op = binaryOpToGLSL(binaryExpr.op);
    char* left = exprToGLSL(*binaryExpr.left);
    char* right = exprToGLSL(*binaryExpr.right);
    char* output = strFormat("%s %s %s", left, op, right);
    free(left);
    free(right);
    return output;
}

char* memberExprToGLSL(const MemberExpr memberExpr) {
    char* expr = exprToGLSL(*memberExpr.expr);
    char* output = strFormat("%s.%s", expr, memberExpr.member.name);
    free(expr);
    return output;
}

char* negateToGLSL(const Negate negate) {
    char* expr = exprToGLSL(*negate.expr);
    char* output = strFormat("-(%s)", expr);
    free(expr);
    return output;
}

char* exprToGLSL(const Expr expr) {
    switch (expr.kind) {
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
        return strdup(expr.var.name);
    case exFnCall:
        return fnCallToGLSL(expr.fnCall);
    case exConstruct:
        return constructToGLSL(expr.construct);
    case exBinary:
        return binaryExprToGLSL(expr.binary);
    case exMember:
        return memberExprToGLSL(expr.member);
    case exNegate:
        return negateToGLSL(expr.negate);
        break;
    }
}

bool isVec(Type type) {
    if (!isPrim(type.def.raw) || type.dimensions.size != 1) {
        return false;
    }
    int32_t dim = *arr_get(int32_t, type.dimensions, 0);
    return dim >= 2 && dim <= 4;
}

const char* primToGLSL(const Prim prim) {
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

char* typeToGLSL(const Type type) {
    // after the preprocessing step there should be no array types left that are not
    // part of a TypedVar (which does not use this function)
    assert(type.dimensions.size == 0);
    return toGLSLType(type).name;
}

char* varDeclToGLSL(const VarDecl varDecl) {
    char* var = typedVarToGLSL(varDecl.var);
    char* expr = exprToGLSL(varDecl.expr);
    char* output = strFormat("%s = %s", var, expr);
    free(var);
    free(expr);
    return output;
}

char* assignToGLSL(const Assign assign) {
    char* expr = exprToGLSL(assign.expr);
    char* output = strFormat("%s = %s", assign.var->name.name, expr);
    free(expr);
    return output;
}

char* returnToGLSL(const Return returnStmt) {
    char* expr = exprToGLSL(returnStmt.expr);
    char* output = strFormat("return %s", expr);
    free(expr);
    return output;
}

char* stmtsToGLSL(const Array stmts) {
    return glslJoin(stmt, Stmt, stmts, "%s;\n%s");
}

char* forLoopToGLSL(const ForLoop forLoop) {
    char* decl = varDeclToGLSL(forLoop.decl);
    char* cond = exprToGLSL(forLoop.cond);
    char* step = assignToGLSL(forLoop.step);
    char* stmts = indent(stmtsToGLSL(forLoop.stmts));
    char* output = strFormat("for (%s; %s; %s) {\n%s;\n}", decl, cond, step, stmts);
    free(decl);
    free(cond);
    free(step);
    free(stmts);
    return output;
}

char* stmtToGLSL(const Stmt stmt) {
    switch (stmt.kind) {
    case stVarDecl:
        return varDeclToGLSL(stmt.varDecl);
    case stExpr:
        return exprToGLSL(stmt.expr);
    case stAssign:
        return assignToGLSL(stmt.assign);
    case stReturn:
        return returnToGLSL(stmt.returnStmt);
    case stForLoop:
        return forLoopToGLSL(stmt.forLoop);
    }
}

char* importToGLSL(const Import import) {
    return strFormat("// <import>");
}

char* constantToGLSL(const Constant constant) {
    char* var = typedVarToGLSL(constant.var);
    char* expr = exprToGLSL(constant.expr);
    char* output = strFormat("const %s = %s;", var, expr);
    free(var);
    free(expr);
    return output;
}

char* uniformToGLSL(const Uniform uniform) {
    char* var = typedVarToGLSL(uniform.var);
    char* output = strFormat("uniform %s;", var);
    free(var);
    return output;
}

char* bufferToGLSL(const Buffer buffer) {
    char* var = typedVarToGLSL(buffer.var);
    char* output = strFormat("buffer %s_buffer_ {\n\t%s;\n};", buffer.var.name.name, var);
    free(var);
    return output;
}

char* fieldToGLSL(const Field field) {
    return typedVarToGLSL(field);
}

char* structToGLSL(const Struct struc) {
    char* fields = indent(glslJoin(field, Field, struc.fields, "%s;\n%s"));
    char* output = strFormat("struct %s {\n%s;\n}", struc.name.name, fields);
    free(fields);
    return output;
}

char* argToGLSL(const Arg arg) {
    return typedVarToGLSL(arg);
}

char* functionToGLSL(const Function function) {
    char* returnType = typeToGLSL(function.returnType);
    char* args = glslJoin(arg, Arg, function.args, "%s, %s");
    char* stmts = indent(stmtsToGLSL(function.stmts));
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

char* fileToGLSL(File file) {
    // preprocess
    Array auxStructs = glslPPFile(&file);

    // generate strings
    char* constants = glslJoin(constant, Constant, file.constants.array, "%s\n%s");
    char* structs = glslJoin(struct, Struct, file.structs.array, "%s\n\n%s");
    char* auxStructsS = glslJoin(struct, Struct, auxStructs, "%s\n\n%s"); // append to the other structs
    char* uniforms = glslJoin(uniform, Uniform, file.uniforms.array, "%s\n\n%s");
    char* buffers = glslJoin(buffer, Buffer, file.buffers.array, "%s\n\n%s");
    char* functions = glslJoin(function, Function, file.functions.array, "%s\n\n%s");
    char* main = functionToGLSL(file.main); // FIXME: weird char at end of main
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
