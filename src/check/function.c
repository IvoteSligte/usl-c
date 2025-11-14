#include "../check.h"
#include "../error.h"
#include "../sltype.h"
#include "env.h"

// Checks for an existing definition of name NAME.name and reports an error if found.
// Returns false on error.
static bool checkDuplicateDefinition(Array* errors, const Env* env, Ident name) {
    bool duplicate = env_has(env, name.name);
    if (duplicate) {
        Error error = mkError(
            name.span,
            "Duplicate definition: '%s' was already declared.",
            name.name);
        arr_push(errors, error);
    }
    return !duplicate;
}

void checkFunction(Array* errors, Env* env, Function* function) {
    if (checkDuplicateDefinition(errors, env, function->name)) {
        fn_map_insert(&env->fns, function->name.name, function);
    }
    VarMap scope = { 0 };

    for (size_t i = 0; i < function->args.size; i++) {
        Arg* arg = arr_get(Arg, function->args, i);
        freeSLType(checkType(errors, env, &arg->type));

        if (var_map_has(&scope, arg->name.name)) {
            Error error = mkError(
                arg->span,
                "Duplicate argument: '%s' was already declared.",
                arg->name.name);
            arr_push(errors, error);
            continue;
        }
        var_map_insert(&scope, arg->name.name, arg);
    }
    SLType returnType = checkType(errors, env, &function->returnType);
    // NOTE: early exit if there are arg / returnType errors?

    env->locals = (LocalMap) { .parent = NULL, .scope = scope };

    for (size_t i = 0; i < function->stmts.size; i++) {
        Stmt* stmt = arr_get(Stmt, function->stmts, i);
        checkStmt(errors, env, returnType, stmt);
    }
    // TODO: check if function always returns (= last stmt always returns?)
    // TODO: check for dead code after statement that always returns (checkStmt -> bool ?)
    local_map_free(&env->locals);
    freeSLType(returnType);
}
