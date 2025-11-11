#include "ast.h"
#include "check.h"
#include "error.h"
#include "hashmap.h"

// TODO: free memory of original string upon replacing it with the pointer to the resolved value
//     during name resolution

// TODO: builtin functions: normalize, length, sqrt, pow (binary op **)
//     maybe provide other functions in a glsl import
//     example: imports { glsl.uintBitsToFloat } (though this one maybe should just use a castF(raw) function)
//     also add an attribute to restrict glsl version associated with builtins: @version(420) // for version 4.20

HASHMAP_DECLARE_STRING(StructMap, struct_map, const Struct*);
HASHMAP_DEFINE_STRING(StructMap, struct_map, const Struct*);
HASHMAP_DECLARE_STRING(PrimMap, prim_map, const Prim*);
HASHMAP_DEFINE_STRING(PrimMap, prim_map, const Prim*);
HASHMAP_DECLARE_STRING(FnMap, fn_map, const Function*);
HASHMAP_DEFINE_STRING(FnMap, fn_map, const Function*);
HASHMAP_DECLARE_STRING(VarMap, var_map, const TypedVar*);
HASHMAP_DEFINE_STRING(VarMap, var_map, const TypedVar*);

typedef struct LocalMap {
    // Map of the surrounding scope, may be NULL.
    struct LocalMap* parent;
    // Map of locals *only* declared in the current scope.
    VarMap scope;
} LocalMap;

bool local_map_has(const LocalMap* restrict map, const char* key) {
    do {
        if (var_map_has(&map->scope, key)) {
            return true;
        }
        map = map->parent;
    } while (map != NULL);
    return false;
}

// Returns NULL if the key is not in the map.
bool local_map_get(const LocalMap* restrict map, const char* key, const TypedVar** restrict out)
    __attribute__((nonnull));

bool local_map_get(const LocalMap* restrict map, const char* key, const TypedVar** restrict out) {
    do {
        if (var_map_get(&map->scope, key, out)) {
            return true;
        }
        map = map->parent;
    } while (map != NULL);
    return NULL;
}

void local_map_free(LocalMap* map) {
    while (map != NULL) {
        var_map_free(&map->scope);
        map = map->parent;
    }
}

typedef struct {
    StructMap structs;
    PrimMap prims;
    FnMap fns;
    VarMap constants;
    VarMap buffers;
    VarMap uniforms;
    LocalMap locals;
} Env;

bool env_has(const Env* env, const char* name)
    __attribute__((nonnull));

bool env_has(const Env* env, const char* name) {
    return struct_map_has(&env->structs, name)
        || prim_map_has(&env->prims, name)
        || fn_map_has(&env->fns, name)
        || var_map_has(&env->constants, name)
        || var_map_has(&env->buffers, name)
        || var_map_has(&env->uniforms, name)
        || local_map_has(&env->locals, name);
}

void env_free(Env* env) {
    struct_map_free(&env->structs);
    prim_map_free(&env->prims);
    fn_map_free(&env->fns);
    var_map_free(&env->constants);
    var_map_free(&env->buffers);
    var_map_free(&env->uniforms);
    local_map_free(&env->locals);
}

// Checks for an existing definition of name NAME.name and reports an error if found.
// Returns false on error.
bool checkDuplicateDefinition(Array* errors, const Env* env, Ident name) {
    // NOTE: in GLSL, functions, types, buffers and variables are defined in different namespaces
    //     and do not clash; probably want to have blocks { } based on those instead of the current
    //     configuration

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

void checkUndefinedType(Array* errors, const Env* env, Type* type) {
    TypeDef def;
    if (struct_map_get(&env->structs, type->name.name, &def.struc)) {
        free(type->name.name);
        type->def = def;
        return;
    }
    if (prim_map_get(&env->prims, type->name.name, &def.prim)) {
        free(type->name.name);
        type->def = def;
        return;
    }
    Error error = mkError(
        type->name.span,
        "Unknown type: '%s' is not declared.",
        type->name.name);
    arr_push(errors, error);
    free(type->name.name);
    type->def.raw = NULL;
}

static void checkStruct(Array* errors, const Env* env, const Struct* struc) {
    for (size_t i = 0; i < struc->fields.size; i++) {
        Field* field = arr_get(Field, struc->fields, i);
        Ident name = field->name;
        for (size_t j = 0; j < i; j++) {
            if (strcmp(arr_get(Field, struc->fields, j)->name.name, name.name) == 0) {
                Error error = mkError(
                    name.span,
                    "Duplicate field: '%s' was already declared.",
                    name.name);
                arr_push(errors, error);
            }
        }
        checkUndefinedType(errors, env, &field->type);
    }
}

static void checkExpr(Array* errors, const Env* env, Expr* expr);

bool checkParamCount(Array* errors, Span span, size_t expected, size_t found) {
    if (found != expected) {
        Error error = mkError(
            span,
            "Parameter count mismatch: expected %zu parameters, found %zu",
            expected, found);
        arr_push(errors, error);
    }
    return found == expected;
}

const size_t NOT_FOUND = ~((size_t)0);

size_t findField(const Array fields, const char* name) {
    arr_iter(Field, fields, i, field, {
        if (strcmp(field->name.name, name) == 0) {
            return i;
        }
    });
    return NOT_FOUND;
}

static void checkVar(Array* errors, const Env* env, Var* var) {
    const TypedVar* decl;
    if (local_map_get(&env->locals, var->name, &decl)) {
        free(var->name);
        var->decl = decl;
        return;
    }
    if (var_map_get(&env->constants, var->name, &decl)) {
        free(var->name);
        var->decl = decl;
        return;
    }
    if (var_map_get(&env->buffers, var->name, &decl)) {
        free(var->name);
        var->decl = decl;
        return;
    }
    if (var_map_get(&env->uniforms, var->name, &decl)) {
        free(var->name);
        var->decl = decl;
        return;
    }
    free(var->name);
    var->decl = NULL;
    Error error = mkError(
        var->span,
        "Undefined variable: '%s' is not defined.",
        var->name);
    arr_push(errors, error);
}

static void checkFnCall(Array* errors, const Env* env, FnCall* fnCall) {
    FnDef def;
    if (fn_map_get(&env->fns, fnCall->name.name, &def.fn)) {
        free(fnCall->name.name);
        fnCall->def = def;
        checkParamCount(errors, fnCall->span, def.fn->args.size, fnCall->params.size);
        arr_iter(Param, fnCall->params, i, param, {
            checkExpr(errors, env, param->expr);
            if (i < def.fn->args.size) {
                param->arg = arr_get(Arg, def.fn->args, i);
            } else {
                // too many args provided to function
                param->arg = NULL;
            }
        });
        return;
    }
    if (prim_map_get(&env->prims, fnCall->name.name, &def.prim)) {
        free(fnCall->name.name);
        fnCall->def = def;
        // TODO: check against prim signature (in check_type.c)

        arr_iter(Param, fnCall->params, i, param, {
            checkExpr(errors, env, param->expr);
            param->arg = NULL;
        });
        return;
    }
    Error error = mkError(
        fnCall->name.span,
        "Undefined function: '%s' is not defined.",
        fnCall->name.name);
    arr_push(errors, error);
    free(fnCall->name.name);
    fnCall->def.raw = NULL;
    arr_iter(Param, fnCall->params, i, param, {
        checkExpr(errors, env, param->expr);
        param->arg = NULL;
    });
}

static void checkArrayCall(Array* errors, const Env* env, ArrayCall* arrCall) {
    checkUndefinedType(errors, env, &arrCall->type);
    arr_iter(Expr, arrCall->exprs, i, expr, checkExpr(errors, env, expr));
}

static void checkConstruct(Array* errors, const Env* env, Construct* construct) {
    const Struct* struc;
    if (!struct_map_get(&env->structs, construct->name.name, &struc)) {
        Error error = mkError(
            construct->span,
            "Undefined struct: '%s' is not defined.",
            construct->name);
        arr_push(errors, error);
        arr_iter(Prop, construct->props, i, prop, {
            checkExpr(errors, env, prop->expr);
            prop->field = NULL;
        });
        free(construct->name.name);
        construct->struc = NULL;
        return;
    }
    free(construct->name.name);
    construct->struc = struc;
    size_t fieldCount = struc->fields.size;
    checkParamCount(errors, construct->span, fieldCount, construct->props.size);

    bool usedFields[fieldCount];
    for (size_t i = 0; i < fieldCount; i++) {
        usedFields[i] = false;
    }
    arr_iter(Prop, construct->props, i, prop, {
        checkExpr(errors, env, prop->expr);
        size_t fieldIndex = findField(struc->fields, prop->name.name);
        if (fieldIndex == NOT_FOUND) {
            Error error = mkError(
                prop->span,
                "Unknown field: struct '%s' has no field '%s'.",
                struc->name.name, prop->name.name);
            arr_push(errors, error);
            free(prop->name.name);
            prop->field = NULL;
            continue;
        }
        free(prop->name.name);
        prop->field = arr_get(Field, struc->fields, fieldIndex);

        if (usedFields[fieldIndex]) {
            Error error = mkError(
                prop->span,
                "Duplicate property: '%s' already used.",
                prop->name.name);
            arr_push(errors, error);
            continue;
        }
        usedFields[fieldIndex] = true;
    });
}

static void checkExpr(Array* errors, const Env* env, Expr* expr) {
    switch (expr->kind) {
    case exNothing:
    case exInt:
    case exFloat:
    case exBool:
        return;
    case exVar:
        return checkVar(errors, env, &expr->var);
    case exFnCall:
        return checkFnCall(errors, env, &expr->fnCall);
    case exArrCall:
        return checkArrayCall(errors, env, &expr->arrCall);
    case exConstruct:
        return checkConstruct(errors, env, &expr->construct);
    case exBinary: {
        checkExpr(errors, env, expr->binary.left);
        checkExpr(errors, env, expr->binary.right);
        return;
    }
    case exMember:
        return checkExpr(errors, env, expr->member.expr);
    case exIndex: {
        checkExpr(errors, env, expr->index.expr);
        checkExpr(errors, env, expr->index.index);
        return;
    }
    case exUnary:
        return checkExpr(errors, env, expr->unary.expr);
    }
}

static void checkVarDecl(Array* errors, Env* env, VarDecl* varDecl) {
    checkUndefinedType(errors, env, &varDecl->var.type);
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

static void checkAssign(Array* errors, Env* env, Assign* assign) {
    // TODO: check for assignment to constants and uniforms since they are readonly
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

static void checkReturn(Array* errors, Env* env, Return* returnStmt) {
    return checkExpr(errors, env, &returnStmt->expr);
}

static void checkStmt(Array* errors, Env* env, Stmt* stmt);

static void checkIfStmt(Array* errors, Env* env, IfStmt* ifStmt) {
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

static void checkForLoop(Array* errors, Env* env, ForLoop* forLoop) {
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

static void checkStmt(Array* errors, Env* env, Stmt* stmt) {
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

static void checkFunction(Array* errors, Env* env, Function* function) {
    VarMap scope = { 0 };

    for (size_t i = 0; i < function->args.size; i++) {
        Arg* arg = arr_get(Arg, function->args, i);
        checkUndefinedType(errors, env, &arg->type);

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
    checkUndefinedType(errors, env, &function->returnType);
    // NOTE: early exit if there are arg / returnType errors?

    env->locals = (LocalMap) { .parent = NULL, .scope = scope };

    for (size_t i = 0; i < function->stmts.size; i++) {
        Stmt* stmt = arr_get(Stmt, function->stmts, i);
        checkStmt(errors, env, stmt);
    }
    // TODO: check if function always returns (= last stmt always returns?)
    // TODO: check for dead code after statement that always returns (checkStmt -> bool ?)
    local_map_free(&env->locals);
}

// Returns an array of Errors.
Array checkDefs(File* file) {
    Array errors = arr_empty;
    Env env = { 0 };

    fn_map_insert(&env.fns, "main", &file->main);

    // TODO: F2, F3, F4, I2, I3, I4, U2, U3, U4, B2, B3, B4, N2, N3, N4, M2, M3, M4, M2x3, M3x2, M4x2, M4x3, M2x4, M3x4
    //     make primitive Def an SLType and just add the aliases

    prim_map_insert(&env.prims, PRIM_NO_TYPE.name, &PRIM_NO_TYPE); // no type
    prim_map_insert(&env.prims, PRIM_FLOAT.name, &PRIM_FLOAT); // float
    prim_map_insert(&env.prims, PRIM_INT.name, &PRIM_INT); // int
    prim_map_insert(&env.prims, PRIM_UINT.name, &PRIM_UINT); // uint
    prim_map_insert(&env.prims, PRIM_BOOL.name, &PRIM_BOOL); // bool
    prim_map_insert(&env.prims, PRIM_NORM.name, &PRIM_NORM); // normalized float

    if (file->imports.array.size > 0) {
        Array* errs = &errors;
        arr_push(errs, mkWarn(file->imports.span, "Imports are not yet supported. Ignoring."));
    }
    arr_iter(Constant, file->constants.array, i, constant, {
        if (checkDuplicateDefinition(&errors, &env, constant->var.name)) {
            var_map_insert(&env.constants, constant->var.name.name, &constant->var);
        }
        checkUndefinedType(&errors, &env, &constant->var.type);
    });
    arr_iter(Struct, file->structs.array, i, struc, {
        if (checkDuplicateDefinition(&errors, &env, struc->name)) {
            struct_map_insert(&env.structs, struc->name.name, struc);
        }
        checkStruct(&errors, &env, struc);
    });
    arr_iter(Uniform, file->uniforms.array, i, uniform, {
        if (checkDuplicateDefinition(&errors, &env, uniform->var.name)) {
            var_map_insert(&env.uniforms, uniform->var.name.name, &uniform->var);
        }
        checkUndefinedType(&errors, &env, &uniform->var.type);
    });
    arr_iter(Buffer, file->buffers.array, i, buffer, {
        if (checkDuplicateDefinition(&errors, &env, buffer->var.name)) {
            var_map_insert(&env.buffers, buffer->var.name.name, &buffer->var);
        }
        checkUndefinedType(&errors, &env, &buffer->var.type);
    });
    arr_iter(Function, file->functions.array, i, function, {
        if (checkDuplicateDefinition(&errors, &env, function->name)) {
            fn_map_insert(&env.fns, function->name.name, function);
        }
        checkFunction(&errors, &env, function);
    });
    checkFunction(&errors, &env, &file->main);

end:
    env_free(&env);
    return errors;
}
