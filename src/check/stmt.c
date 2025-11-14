#include "../error.h"
#include "check.h"
#include "env.h"

void checkVarDecl(Array* errors, Env* env, VarDecl* varDecl) {
    checkType(errors, env, &varDecl->var.type);
    checkExpr(errors, env, &varDecl->expr);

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

void checkAssign(Array* errors, Env* env, Assign* assign) {
    // TODO: check for assignment to constants since they are readonly
    // TODO: also allow assignment to buffers, arrays and fields

    checkExpr(errors, env, &assign->expr);
    const TypedVar* var;
    if (local_map_get(&env->locals, assign->name.name, &var)) {
        free(assign->name.name);
        assign->var = var;
    } else {
        Error error = mkError(
            assign->name.span,
            "Undefined variable: variable '%s' is not defined.",
            assign->name.name);
        arr_push(errors, error);
        free(assign->name.name);
        assign->var = NULL;
    }
}

void checkReturn(Array* errors, Env* env, Return* returnStmt) {
    return checkExpr(errors, env, &returnStmt->expr);
}


void checkIfStmt(Array* errors, Env* env, IfStmt* ifStmt) {
    // enter temporary scope
    LocalMap parent = env->locals;
    env->locals = (LocalMap) { .parent = &parent, .scope = { 0 } };

    checkExpr(errors, env, &ifStmt->cond);
    arr_iter(Stmt, ifStmt->stmts, i, stmt, {
        checkStmt(errors, env, stmt);
    });
    // exit temporary scope
    var_map_free(&env->locals.scope);
    env->locals = parent;
}

void checkForLoop(Array* errors, Env* env, ForLoop* forLoop) {
    // enter temporary scope
    LocalMap parent = env->locals;
    env->locals = (LocalMap) { .parent = &parent, .scope = { 0 } };

    checkVarDecl(errors, env, &forLoop->decl);
    checkExpr(errors, env, &forLoop->cond);
    checkAssign(errors, env, &forLoop->step);
    arr_iter(Stmt, forLoop->stmts, i, stmt, {
        checkStmt(errors, env, stmt);
    });
    // exit temporary scope
    var_map_free(&env->locals.scope);
    env->locals = parent;
}

void checkStmt(Array* errors, Env* env, Stmt* stmt) {
    switch (stmt->kind) {
    case stExpr:
        return checkExpr(errors, env, &stmt->expr);
    case stVarDecl:
        return checkVarDecl(errors, env, &stmt->varDecl);
    case stAssign:
        return checkAssign(errors, env, &stmt->assign);
    case stReturn:
        return checkReturn(errors, env, &stmt->returnStmt);
    case stIfStmt:
        return checkIfStmt(errors, env, &stmt->ifStmt);
    case stForLoop:
        return checkForLoop(errors, env, &stmt->forLoop);
    }
}
