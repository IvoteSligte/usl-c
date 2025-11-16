#include "../check.h"
#include "../error.h"
#include "../sltype.h"
#include "env.h"

void checkVarDecl(Array* errors, Env* env, VarDecl* varDecl) {
    SLType exprType = checkExpr(errors, env, &varDecl->expr);
    SLType varType = checkType(errors, env, &varDecl->var.type);
    if (!isErrType(varType) && !isErrType(exprType)) {
        checkTypeEquals(errors, "Variable declaration", varDecl->span, exprType, varType);
    }
    freeSLType(varType);
    freeSLType(exprType);

    if (var_map_has(&env->locals.scope, varDecl->var.name.name)) {
        Error error = mkError(
            varDecl->span,
            "Local redefinition: variable '%s' is already defined.",
            varDecl->var.name.name);
        arr_push(errors, error);
        return;
    }
    var_map_insert(&env->locals.scope, varDecl->var.name.name, &varDecl->var);
}

void checkAssign(Array* errors, const Env* env, Assign* assign) {
    // TODO: check for assignment to constants since they are readonly
    // TODO: also allow assignment to buffers, arrays and fields

    SLType exprType = checkExpr(errors, env, &assign->expr);
    const TypedVar* var;
    if (!local_map_get(&env->locals, assign->name.name, &var)) {
        Error error = mkError(
            assign->name.span,
            "Undefined variable: variable '%s' is not defined.",
            assign->name.name);
        arr_push(errors, error);
        freeSLType(exprType);
        return;
    }
    SLType varType = getSLType(env, var->type);
    if (isErrType(exprType) || isErrType(varType)) {
        goto free;
    }
    switch (assign->op) {
    case assNormal:
        checkTypeEquals(errors, "Assignment", assign->span, exprType, varType);
        goto free;
    case assAdd:
    case assSub:
        if (!canArithTypes(exprType, varType)) {
            goto err;
        }
        goto free;
    case assMul:
    case assDiv:
        if (!canMulTypes(exprType, varType)) {
            goto err;
        }
        goto free;
    }
    __builtin_unreachable();

err:;
    char* varTypeS = typeString(varType);
    char* exprTypeS = typeString(exprType);
    Error error = mkError(
        assign->span,
        "Invalid assignment: cannot do '%s' %s '%s'.",
        varTypeS, assignOpString(assign->op), exprTypeS);
    arr_push(errors, error);
free:
    freeSLType(exprType);
    freeSLType(varType);
}

void checkReturn(Array* errors, const Env* env, const SLType returnType, Return* returnStmt) {
    SLType exprType = checkExpr(errors, env, &returnStmt->expr);
    if (isErrType(exprType)) {
        return;
    }
    Span span = returnStmt->expr.kind == exNothing ? returnStmt->span : returnStmt->expr.span;
    checkTypeEquals(errors, "Return", span, exprType, returnType);
    freeSLType(exprType);
}

void checkCondition(Array* errors, const Env* env, Expr* condition) {
    SLType type = checkExpr(errors, env, condition);
    if (type.def.raw != &PRIM_BOOL) {
        Error error = mkError(
            condition->span,
            "Invalid condition type: expected B, found '%s'",
            typeString(type));
        arr_push(errors, error);
    }
    freeSLType(type);
}

void checkIfStmt(Array* errors, Env* env, const SLType returnType, IfStmt* ifStmt) {
    // enter temporary scope
    LocalMap parent = env->locals;
    env->locals = (LocalMap) { .parent = &parent, .scope = { 0 } };

    checkCondition(errors, env, &ifStmt->cond);
    arr_iter(Stmt, ifStmt->stmts, i, stmt, {
        checkStmt(errors, env, returnType, stmt);
    });
    // exit temporary scope
    var_map_free(&env->locals.scope);
    env->locals = parent;
}

void checkForLoop(Array* errors, Env* env, const SLType returnType, ForLoop* forLoop) {
    // enter temporary scope
    LocalMap parent = env->locals;
    env->locals = (LocalMap) { .parent = &parent, .scope = { 0 } };

    checkVarDecl(errors, env, &forLoop->decl);
    checkExpr(errors, env, &forLoop->cond);
    checkAssign(errors, env, &forLoop->step);
    arr_iter(Stmt, forLoop->stmts, i, stmt, {
        checkStmt(errors, env, returnType, stmt);
    });
    // exit temporary scope
    var_map_free(&env->locals.scope);
    env->locals = parent;
}

void checkStmt(Array* errors, Env* env, const SLType returnType, Stmt* stmt) {
    switch (stmt->kind) {
    case stExpr:
        return freeSLType(checkExpr(errors, env, &stmt->expr));
    case stVarDecl:
        return checkVarDecl(errors, env, &stmt->varDecl);
    case stAssign:
        return checkAssign(errors, env, &stmt->assign);
    case stReturn:
        return checkReturn(errors, env, returnType, &stmt->returnStmt);
    case stIfStmt:
        return checkIfStmt(errors, env, returnType, &stmt->ifStmt);
    case stForLoop:
        return checkForLoop(errors, env, returnType, &stmt->forLoop);
    }
}
