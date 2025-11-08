#include "array.h"
#include "ast.h"
#include "format.h"
#include "glsl.h"
#include "string.h"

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

const char* binaryOpToGLSL(BinaryOp binaryOp) {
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

char* typedVarToGLSL(TypedVar var) {
    // FIXME: float f[3]; instead of float[3] f;
    char* type = typeToGLSL(var.type);
    char* output = strFormat("%s %s", type, var.name.name);
    free(type);
    return output;
}

char* paramToGLSL(Param param) {
    return exprToGLSL(*param.expr);
}

char* fnCallToGLSL(FnCall fnCall) {
    char* params = glslJoin(param, Param, fnCall.params, "%s, %s");
    char* output = strFormat("%s(%s)", fnCall.name.name, params);
    free(params);
    return output;
}

char* propToGLSL(Prop prop) {
    return exprToGLSL(*prop.expr);
}

char* constructToGLSL(Construct construct) {
    // FIXME: properly order properties
    char* params = glslJoin(prop, Prop, construct.props, "%s, %s");
    char* output = strFormat("%s(%s)", construct.struc->name, params);
    free(params);
    return output;
}

char* binaryExprToGLSL(BinaryExpr binaryExpr) {
    const char* op = binaryOpToGLSL(binaryExpr.op);
    char* left = exprToGLSL(*binaryExpr.left);
    char* right = exprToGLSL(*binaryExpr.right);
    char* output = strFormat("(%s) %s (%s)", left, op, right);
    free(left);
    free(right);
    return output;
}

char* memberExprToGLSL(MemberExpr memberExpr) {
    char* expr = exprToGLSL(*memberExpr.expr);
    char* output = strFormat("%s.%s", expr, memberExpr.member.name);
    free(expr);
    return output;
}

char* negateToGLSL(Negate negate) {
    char* expr = exprToGLSL(*negate.expr);
    char* output = strFormat("-(%s)", expr);
    free(expr);
    return output;
}

char* exprToGLSL(Expr expr) {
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

char* typeToGLSL(Type type) {
    if (strlen(type.name.name) == 1) {
        bool isVector = false;
        int32_t dim;
        if (type.dimensions.size == 1) {
            dim = *arr_get(int32_t, type.dimensions, 0);
            isVector = dim >= 2 && dim <= 4;
        }
        switch (type.name.name[0]) {
        case 'F':
            if (isVector)
                return strFormat("vec%i", dim);
            else
                return strdup("float");
        case 'I':
            if (isVector)
                return strFormat("ivec%i", dim);
            else
                return strdup("int");
        case 'U':
            if (isVector)
                return strFormat("uvec%i", dim);
            else
                return strdup("uint");
        case 'B':
            if (isVector)
                return strFormat("bvec%i", dim);
            else
                return strdup("bool");
        }
    }
    if (strcmp(type.name.name, PRIM_NO_TYPE.name) == 0) {
        return strdup("void");
    }
    char* s = strdup(type.name.name);
    for (size_t i = 0; i < type.dimensions.size; i++) {
        char* newS = strFormat("%s[%i]", s, arr_get(int32_t, type.dimensions, i));
        free(s);
        s = newS;
    }
    return s;
}

char* varDeclToGLSL(VarDecl varDecl) {
    // TODO: array [] of type after name
    char* var = typedVarToGLSL(varDecl.var);
    char* expr = exprToGLSL(varDecl.expr);
    char* output = strFormat("%s = %s", var, expr);
    free(var);
    free(expr);
    return output;
}

char* assignToGLSL(Assign assign) {
    char* expr = exprToGLSL(assign.expr);
    char* output = strFormat("%s = %s", assign.name.name, expr);
    free(expr);
    return output;
}

char* returnToGLSL(Return returnStmt) {
    char* expr = exprToGLSL(returnStmt.expr);
    char* output = strFormat("return %s", expr);
    free(expr);
    return output;
}

char* stmtsToGLSL(Array stmts) {
    return glslJoin(stmt, Stmt, stmts, "%s;\n%s");
}

char* forLoopToGLSL(ForLoop forLoop) {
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

char* stmtToGLSL(Stmt stmt) {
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

char* importToGLSL(Import import) {
    return strFormat("// <import>");
}

char* constantToGLSL(Constant constant) {
    char* var = typedVarToGLSL(constant.var);
    char* expr = exprToGLSL(constant.expr);
    char* output = strFormat("const %s = %s;", var, expr);
    free(var);
    free(expr);
    return output;
}

char* uniformToGLSL(Uniform uniform) {
    char* var = typedVarToGLSL(uniform.var);
    char* output = strFormat("uniform %s;", var);
    free(var);
    return output;
}

char* bufferToGLSL(Buffer buffer) {
    char* var = typedVarToGLSL(buffer.var);
    char* output = strFormat("buffer %sBuffer {\n\t%s;\n};", buffer.var.name, var);
    free(var);
    return output;
}

char* fieldToGLSL(Field field) {
    return typedVarToGLSL(field);
}

char* structToGLSL(Struct struc) {
    char* fields = indent(glslJoin(field, Field, struc.fields, "%s\n%s"));
    char* output = strFormat("struct %s {\n%s\n}", struc.name.name, fields);
    free(fields);
    return output;
}

char* argToGLSL(Arg arg) {
    return typedVarToGLSL(arg);
}

char* functionToGLSL(Function function) {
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
    char* constants = glslJoin(constant, Constant, file.constants.array, "%s\n\n%s");
    char* structs = glslJoin(struct, Struct, file.structs.array, "%s\n\n%s");
    char* uniforms = glslJoin(uniform, Uniform, file.uniforms.array, "%s\n\n%s");
    char* buffers = glslJoin(buffer, Buffer, file.buffers.array, "%s\n\n%s");
    char* functions = glslJoin(function, Function, file.functions.array, "%s\n\n%s");
    char* main = functionToGLSL(file.main); // FIXME: weird char at end of main
    char* output = strFormat(
        "%s\n\n%s\n\n%s\n\n%s\n\n%s\n\n%s\n\n%s\n",
        constants, structs, uniforms, buffers, functions, main);
    free(constants);
    free(structs);
    free(uniforms);
    free(buffers);
    free(functions);
    free(main);
    return output;
}
