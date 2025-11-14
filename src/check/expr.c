#include "../error.h"
#include "check.h"
#include "env.h"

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

void checkVar(Array* errors, const Env* env, Var* var) {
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
    Error error = mkError(
        var->span,
        "Undefined variable: '%s' is not defined.",
        var->name);
    free(var->name);
    var->decl = NULL;
    arr_push(errors, error);
}

void checkFnCall(Array* errors, const Env* env, FnCall* fnCall) {
    FnDef def;
    if (fn_map_get(&env->fns, fnCall->name.name, &def.fn)) {
        free(fnCall->name.name);
        fnCall->def = def;
        checkParamCount(errors, fnCall->span, def.fn->args.size, fnCall->params.size);
        arr_iter(Param, fnCall->params, i, param, {
            checkExpr(errors, env, param->expr);
        });
        return;
    }
    if ((def.prim = getPrim(fnCall->name.name)) != NULL) {
        free(fnCall->name.name);
        fnCall->def = def;
        // TODO: check against prim signature (in check_type.c)

        arr_iter(Param, fnCall->params, i, param, {
            checkExpr(errors, env, param->expr);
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
    });
}

void checkConstruct(Array* errors, const Env* env, Construct* construct) {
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

void checkExpr(Array* errors, const Env* env, Expr* expr) {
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
    case exRepeat:
        return checkExpr(errors, env, expr->repeat.expr);
    case exUnary:
        return checkExpr(errors, env, expr->unary.expr);
    }
}
