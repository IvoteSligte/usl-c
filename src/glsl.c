#include "format.h"
#include "glsl.h"

// TODO: type coersion (separate pass?)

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

char* paramToGLSL(Param param) {
    return exprToGLSL(*param.expr);
}

char* paramsToGLSL(Array params) {
    char* output = strdup("");
    for (size_t i = 0; i < params.size; i++) {
        char* param = paramToGLSL(arr_get(Param, params, i));
        output = strFormat("%s, %s", output, param);
        free(param);
    }
    return output;
}

char* fnCallToGLSL(FnCall fnCall) {
    // NOTE: assumes parameters are ordered properly, since parameter names are discarded
    char* params = paramsToGLSL(fnCall.params);
    char* output = strFormat("%s(%s)", fnCall.name.name, params);
    free(params);
    return output;
}

char* binaryExprToGLSL(BinaryExpr binaryExpr) {
    const char* op = binaryOpToGLSL(binaryExpr.op);
    char* left = exprToGLSL(*binaryExpr.left);
    char* right = exprToGLSL(*binaryExpr.right);
    char* output = strFormat("%s %s %s");
    free(left);
    free(right);
    return output;
}

char* memberExprToGLSL(MemberExpr memberExpr) {
    return strFormat("");
}

char* negateToGLSL(Negate negate) {
    return strFormat("");
}

char* exprToGLSL(Expr expr) {
    switch (expr.kind) {
    case exInt:
        return strFormat("%i", expr.intLit);
    case exFloat:
        return strFormat("%f", expr.floatLit);
    case exVar:
        return strdup(expr.varName.name);
    case exFnCall:
        return fnCallToGLSL(expr.fnCall);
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
    // TODO: primitive types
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
    char* type = typeToGLSL(varDecl.type);
    char* expr = exprToGLSL(varDecl.expr);
    char* output = strFormat("%s %s = %s;", type, varDecl.name.name, expr);
    free(type);
    free(expr);
    return output;
}

char* assignToGLSL(Assign assign) {
    char* expr = exprToGLSL(assign.expr);
    char* output = strFormat("%s = %s;", assign.name.name, expr);
    free(expr);
    return output;
}

char* returnToGLSL(Return returnStmt) {
    char* expr = exprToGLSL(returnStmt.expr);
    char* output = strFormat("return %s;", expr);
    free(expr);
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
    }
}

char* importToGLSL(Import import) {
    return strFormat("// <import>");
}

char* constantToGLSL(Constant constant) {
    char* type = typeToGLSL(constant.type);
    char* expr = exprToGLSL(constant.expr);
    char* output = strFormat("const %s %s = %s;", type, constant.name.name, expr);
    free(type);
    free(expr);
    return output;
}

char* uniformToGLSL(Uniform uniform) {
    char* type = typeToGLSL(uniform.type);
    char* output = strFormat("%s %s;", type, uniform.name.name);
    free(type);
    return output;
}

char* bufferToGLSL(Buffer buffer) {
    char* type = typeToGLSL(buffer.type);
    char* output = strFormat("%s %s;", type, buffer.name.name);
    free(type);
    return output;
}

char* fieldToGLSL(Field field) {
    char* type = typeToGLSL(field.type);
    char* output = strFormat("%s %s;", type, field.name.name);
    free(type);
    return output;
}

char* fieldsToGLSL(Array fields) {
    char* output = strdup("");
    for (size_t i = 0; i < fields.size; i++) {
        char* field = fieldToGLSL(arr_get(Field, fields, i));
        output = strFormat("%s\n%s", output, field);
        free(field);
    }
    return output;
}

char* structToGLSL(Struct struc) {
    char* fields = fieldsToGLSL(struc.fields);
    char* output = strFormat("struct %s {\n%s\n}", struc.name.name, fields);
    free(fields);
    return output;
}

char* argToGLSL(Arg arg) {
    char* type = typeToGLSL(arg.type);
    char* output = strFormat("%s %s", type, arg.name.name);
    free(type);
    return output;
}

char* argsToGLSL(Array args) {
    char* output = strdup("");
    for (size_t i = 0; i < args.size; i++) {
        char* arg = argToGLSL(arr_get(Arg, args, i));
        output = strFormat("%s, %s", output, arg);
        free(arg);
    }
    return output;
}

char* stmtsToGLSL(Array stmts) {
    char* output = strdup("");
    for (size_t i = 0; i < stmts.size; i++) {
        char* stmt = stmtToGLSL(arr_get(Stmt, stmts, i));
        output = strFormat("%s\n%s", output, stmt);
        free(stmt);
    }
    return output;
}

char* functionToGLSL(Function function) {
    char* returnType = typeToGLSL(function.returnType);
    char* args = argsToGLSL(function.args);
    char* stmts = stmtsToGLSL(function.stmts);
    char* output = strFormat(
        "%s %s(%s) {\n%s\n}",
        returnType,
        function.name.name,
        args,
        stmts);
    free(returnType);
    free(args);
    free(stmts);
    return output;
}

char* constantsToGLSL(Constants constants) {
    char* output = strdup("");
    for (size_t i = 0; i < constants.array.size; i++) {
        char* constant = constantToGLSL(arr_get(Constant, constants.array, i));
        output = strFormat("%s\n%s", output, constant);
        free(constant);
    }
    return output;
}

char* structsToGLSL(Structs structs) {
    char* output = strdup("");
    for (size_t i = 0; i < structs.array.size; i++) {
        char* struc = structToGLSL(arr_get(Struct, structs.array, i));
        output = strFormat("%s\n%s", output, struc);
        free(struc);
    }
    return output;
}

char* uniformsToGLSL(Uniforms uniforms) {
    char* output = strdup("");
    for (size_t i = 0; i < uniforms.array.size; i++) {
        char* uniform = uniformToGLSL(arr_get(Uniform, uniforms.array, i));
        output = strFormat("%s\n%s", output, uniform);
        free(uniform);
    }
    return output;
}

char* buffersToGLSL(Buffers buffers) {
    char* output = strdup("");
    for (size_t i = 0; i < buffers.array.size; i++) {
        char* buffer = bufferToGLSL(arr_get(Buffer, buffers.array, i));
        output = strFormat("%s\n%s", output, buffer);
        free(buffer);
    }
    return output;
}

char* functionsToGLSL(Functions functions) {
    char* output = strdup("");
    for (size_t i = 0; i < functions.array.size; i++) {
        char* function = functionToGLSL(arr_get(Function, functions.array, i));
        output = strFormat("%s\n%s", output, function);
        free(function);
    }
    return output;
}

char* fileToGLSL(File file) {
    char* constants = constantsToGLSL(file.constants);
    char* structs = structsToGLSL(file.structs);
    char* uniforms = uniformsToGLSL(file.uniforms);
    char* buffers = buffersToGLSL(file.buffers);
    char* functions = functionsToGLSL(file.functions);
    char* output = strFormat(
        "%s\n%s\n%s\n%s\n%s\n%s\n",
        constants, structs, uniforms, buffers, functions);
    free(constants);
    free(structs);
    free(uniforms);
    free(buffers);
    free(functions);
    return output;
}
