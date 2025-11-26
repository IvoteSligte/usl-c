#include "../check.h"
#include "../error.h"
#include "../sltype.h"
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

SLType checkVar(Array* errors, const Env* env, Var* var) {
    const TypedVar* decl;
    if (local_map_get(&env->locals, var->name, &decl)) {
        return getSLType(env, decl->type);
    }
    if (var_map_get(&env->constants, var->name, &decl)) {
        // TODO: annotate Type/SLType with mutability (false for constants and readonly buffers)
        return getSLType(env, decl->type);
    }
    if (var_map_get(&env->buffers, var->name, &decl)) {
        return getSLType(env, decl->type);
    }
    Error error = mkError(
        var->span,
        "Undefined variable: '%s' is not defined.",
        var->name);
    arr_push(errors, error);
    return SLTYPE_ERR;
}

int32_t typeFlatSize(Array dimensions) {
    size_t dim = 1;
    arr_iter(int32_t, dimensions, i, d, dim *= *d);
    assert(dim <= INT32_MAX);
    return dim;
}

SLType checkFnCall(Array* errors, const Env* env, FnCall* fnCall) {
    const Function* fn = NULL;
    if (fn_map_get(&env->fns, fnCall->name.name, &fn)) {
        checkParamCount(errors, fnCall->span, fn->args.size, fnCall->params.size);

        arr_iter(Param, fnCall->params, i, param, {
            SLType exprType = checkExpr(errors, env, param->expr);
            if (isErrType(exprType) || (i >= fn->args.size)) {
                goto cont;
            }
            SLType argType = viewSLType(env, arr_get(Arg, fn->args, i)->type);
            if (!isErrType(argType)) {
                checkTypeEquals(errors, "Parameter", param->expr->span, exprType, argType);
            }
        cont:
            freeSLType(exprType);
        });
        return getSLType(env, fn->returnType);
    }
    const Prim* prim;
    if ((prim = getPrim(fnCall->name.name)) != NULL) {
        // TODO: check against prim signature

        // since typeof(size) == int32_t is the type of the dimensions array, do not change.
        int32_t size = 0;
        bool paramError = false;
        TypeDef typeDef = (TypeDef) { .prim = prim };

        arr_iter(Param, fnCall->params, i, param, {
            SLType exprType = checkExpr(errors, env, param->expr);
            if (isErrType(exprType)) {
                paramError = true;
                continue;
            }
            if (!typeBaseEquals(exprType.def, typeDef)) {
                Error error = mkError(
                    param->span,
                    "Array function parameter mismatch: expected '%s' or array of '%s', found '%s'.",
                    prim->name, typeBaseString(exprType.def));
                arr_push(errors, error);
            }
            size += typeFlatSize(exprType.dimensions);
            freeSLType(exprType);
        });
        // TODO: also allow returning matrices (maybe restrict syntax to T[](arg1, arg2, arg3)
        //     and T[][N](arg1, arg2, arg3) for vector and matrix respectively?)
        //     currently even matrices are flattened.
        return paramError ? SLTYPE_ERR : (SLType) {
            .def.prim = prim,
            .dimensions = size > 1 ? arr_one(size) : arr_empty,
        };
    }
    Error error = mkError(
        fnCall->name.span,
        "Undefined function: '%s' is not defined.",
        fnCall->name.name);
    arr_push(errors, error);
    arr_iter(Param, fnCall->params, i, param, {
        freeSLType(checkExpr(errors, env, param->expr));
    });
    return SLTYPE_ERR;
}

SLType checkConstruct(Array* errors, const Env* env, Construct* construct) {
    const Struct* struc;
    if (!struct_map_get(&env->structs, construct->name.name, &struc)) {
        Error error = mkError(
            construct->span,
            "Undefined struct: '%s' is not defined.",
            construct->name);
        arr_push(errors, error);
        arr_iter(Prop, construct->props, i, prop, {
            freeSLType(checkExpr(errors, env, prop->expr));
        });
        return SLTYPE_ERR;
    }
    size_t fieldCount = struc->fields.size;
    checkParamCount(errors, construct->span, fieldCount, construct->props.size);

    bool usedFields[fieldCount];
    for (size_t i = 0; i < fieldCount; i++) {
        usedFields[i] = false;
    }
    arr_iter(Prop, construct->props, i, prop, {
        size_t fieldIndex = findField(struc->fields, prop->name.name);
        if (fieldIndex == NOT_FOUND) {
            Error error = mkError(
                prop->span,
                "Unknown field: struct '%s' has no field '%s'.",
                struc->name.name, prop->name.name);
            arr_push(errors, error);
            continue;
        }
        if (usedFields[fieldIndex]) {
            Error error = mkError(
                prop->span,
                "Duplicate property: '%s' already used.",
                prop->name.name);
            arr_push(errors, error);
            continue;
        }
        usedFields[fieldIndex] = true;

        SLType exprType = checkExpr(errors, env, prop->expr);
        if (isErrType(exprType)) {
            continue;
        }
        SLType argType = viewSLType(env, arr_get(Field, struc->fields, fieldIndex)->type);
        if (!isErrType(argType)) {
            checkTypeEquals(errors, "Property", prop->expr->span, exprType, argType);
        }
        freeSLType(exprType);
    });
    return (SLType) {
        .def.struc = struc,
        .dimensions = arr_empty,
    };
}

SLType checkBinaryExpr(Array* errors, const Env* env, const BinaryExpr* binary) {
    Span span = joinSpans(binary->left->span, binary->right->span);
    SLType left = checkExpr(errors, env, binary->left);
    SLType right = checkExpr(errors, env, binary->right);
    if (isErrType(left) || isErrType(right)) {
        goto err;
    }
    switch (binary->op) {
    case opEq:
    case opNeq:
        if (!typeEquals(left, right)) {
            goto report_err;
        }
        goto return_bool;
    case opAdd:
    case opSub:
    case opMul:
    case opDiv:
        if (!canArithTypes(left, right)) {
            goto report_err;
        }
        goto return_left;
    case opAnd:
    case opOr:
        if (left.def.raw != &PRIM_BOOL || right.def.raw != &PRIM_BOOL || !typeDimEquals(left, right)) {
            goto report_err;
        }
        goto return_left;
    case opBitAnd:
    case opBitOr:
    case opXor:
    case opShl:
    case opShr:
        if (!canBitManipTypes(left, right)) {
            goto report_err;
        }
        goto return_left;
    case opLeq:
    case opGeq:
    case opLt:
    case opGt: {
        if (!canOrderTypes(left, right)) {
            goto report_err;
        }
        goto return_bool;
    }
    }
    __builtin_unreachable();

return_left:
    freeSLType(right);
    return left;
return_bool:
    freeSLType(left);
    freeSLType(right);
    return SLTYPE_BOOL;
report_err:;
    char* leftS = typeString(left);
    char* rightS = typeString(right);
    Error error = mkError(
        span,
        "Invalid binary operation: '%s' %s '%s' is not a legal operation.",
        leftS, binaryOpString(binary->op), rightS);
    free(leftS);
    free(rightS);
    arr_push(errors, error);
err:
    freeSLType(left);
    freeSLType(right);
    return SLTYPE_ERR;
}

SLType checkMember(Array* errors, const Env* env, const MemberExpr* member) {
    SLType exprType = checkExpr(errors, env, member->expr);

    if (isErrType(exprType)) {
        return SLTYPE_ERR;
    }
    if (isTypeArray(exprType)) {
        // TODO: array of primitive types allows .xyzw .rgb .uv (splat) access

        char* typeS = typeString(exprType);
        Error error = mkError(
            member->span,
            "Array member access: array type '%s' does not have member '%s'.",
            typeS, member->member.name);
        free(typeS);
        arr_push(errors, error);
        goto err;
    }
    // should be non-null, otherwise we would have gotten an error in checkExpr(member->expr)
    assert(exprType.def.raw != NULL);

    // NOTE: do primitive types float and int allow .xxxx splatting?
    if (isPrimPtr(exprType.def.raw)) {
        Span span = member->expr->span;
        Error error = mkError(
            span,
            "Scalar member access: scalar type %s does not have members.",
            exprType.def.prim->name);
        arr_push(errors, error);
        goto err;
    }
    const Struct* struc = exprType.def.struc;
    arr_iter(Field, struc->fields, i, field, {
        if (strcmp(field->name.name, member->member.name) == 0) {
            freeSLType(exprType);
            return getSLType(env, field->type);
        }
    });
    // field not found
    Span span = member->expr->span;
    Error error = mkError(
        span,
        "Undefined field: '%s' is not a field of struct '%s'.",
        member->member.name, struc->name.name);
    arr_push(errors, error);
err:
    freeSLType(exprType);
    return SLTYPE_ERR;
}

SLType checkIndex(Array* errors, const Env* env, const IndexExpr* index) {
    SLType type = checkExpr(errors, env, index->expr);
    freeSLType(checkExpr(errors, env, index->index));

    if (isErrType(type)) {
        return SLTYPE_ERR;
    }
    if (!isTypeArray(type)) {
        // TODO: array of primitive types allows .xyzw .rgb .uv (splat) access

        char* typeS = typeString(type);
        Error error = mkError(
            index->span,
            "Scalar indexing: cannot index non-array type '%s'.",
            typeS);
        free(typeS);
        arr_push(errors, error);
        freeSLType(type);
        return SLTYPE_ERR;
    }
    // return element type
    Array dimensions = arr_extract(int32_t, type.dimensions, 1, type.dimensions.size);
    freeSLType(type);
    return (SLType) { .def = type.def, .dimensions = dimensions };
}

SLType checkRepeat(Array* errors, const Env* env, const Repeat* repeat) {
    SLType type = checkExpr(errors, env, repeat->expr);
    if (isErrType(type)) {
        return SLTYPE_ERR;
    }
    int32_t count = repeat->count;
    // TODO: check that count != 0
    return (SLType) {
        .def = type.def,
        .dimensions = arr_add_front(type.dimensions, count),
    };
}

void reportInvalidUnaryOp(Array* errors, Span span, UnaryOp op, SLType type) {
    char* typeS = typeString(type);
    Error error = mkError(
        span,
        "Invalid unary operation: %s'%s' is not a legal operation.",
        unaryOpString(op),
        typeS);
    free(typeS);
    freeSLType(type);
    arr_push(errors, error);
}

SLType checkUnaryExpr(Array* errors, const Env* env, const UnaryExpr* unary) {
    SLType type = checkExpr(errors, env, unary->expr);
    if (isErrType(type)) {
        return SLTYPE_ERR;
    }
    switch (unary->op) {
    case opNeg:
        if (!isPrimSigned(type.def.raw)) {
            goto err;
        }
        return type;
    case opNot:
        if (type.def.raw != &PRIM_BOOL) {
            // cannot predict array dimensionality on error
            goto err;
        }
        return type;
    case opFlip:
        if (!isPrimInteger(type.def.raw)) {
            goto err;
        }
        return type;
    }
    __builtin_unreachable();
err:
    reportInvalidUnaryOp(errors, unary->span, unary->op, type);
    freeSLType(type);
    return SLTYPE_ERR;
}

SLType checkExpr(Array* errors, const Env* env, Expr* expr) {
    SLType type;
    switch (expr->kind) {
    case exNothing:
        type = SLTYPE_NO_TYPE;
        break;
    case exInt:
        type = SLTYPE_UINT;
        break;
    case exFloat:
        type = SLTYPE_FLOAT;
        break;
    case exBool:
        type = SLTYPE_BOOL;
        break;
    case exVar:
        type = checkVar(errors, env, &expr->var);
        break;
    case exFnCall:
        type = checkFnCall(errors, env, &expr->fnCall);
        break;
    case exConstruct:
        type = checkConstruct(errors, env, &expr->construct);
        break;
    case exBinary:
        type = checkBinaryExpr(errors, env, &expr->binary);
        break;
    case exMember:
        type = checkMember(errors, env, &expr->member);
        break;
    case exIndex:
        type = checkIndex(errors, env, &expr->index);
        break;
    case exRepeat:
        type = checkRepeat(errors, env, &expr->repeat);
        break;
    case exUnary:
        type = checkUnaryExpr(errors, env, &expr->unary);
        break;
    default:
        // checks for reachability with -fsanitize=undefined
        __builtin_unreachable();
    }
    if (isErrType(type)) {
        return SLTYPE_ERR;
    }
    // save the type of the expression
    expr->type.name = typeBaseString(type.def);
    expr->type.dimensions = arr_copy(int32_t, type.dimensions);
    return type;
}
