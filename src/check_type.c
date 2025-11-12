#include "check.h"
#include "error.h"
#include "prim.h"
#include "sltype.h"
#include <assert.h>

bool checkTypeEquals(Array* errors, const char* errPrefix, Span span, SLType srcType, SLType dstType) {
    bool valid = typeEquals(srcType, dstType);
    if (!valid) {
        char* src = typeString(srcType);
        char* dst = typeString(dstType);
        Error error = mkError(
            span,
            "%s type mismatch: expected '%s', found '%s'.",
            errPrefix, dst, src);
        free(src);
        free(dst);
        arr_push(errors, error);
    }
    return valid;
}

static SLType checkExpr(Array* errors, const Expr* expr);

void reportInvalidBinaryOp(Array* errors, Span span, BinaryOp op, SLType left, SLType right) {
    char* leftS = typeString(left);
    char* rightS = typeString(right);
    Error error = mkError(
        span,
        "Invalid binary operation: '%s' %s '%s' is not a legal operation.",
        leftS, binaryOpString(op), rightS);
    free(leftS);
    free(rightS);
    arr_push(errors, error);
}

static SLType checkBinaryExpr(Array* errors, const BinaryExpr* binExpr) {
    Span span = joinSpans(binExpr->left->span, binExpr->right->span);
    SLType left = checkExpr(errors, binExpr->left);
    SLType right = checkExpr(errors, binExpr->right);
    if (isErrType(left) || isErrType(right)) {
        goto err;
    }
    switch (binExpr->op) {
    case opEq:
    case opNeq:
        if (!typeEquals(left, right)) {
            reportInvalidBinaryOp(errors, span, binExpr->op, left, right);
        }
        freeSLType(left);
        freeSLType(right);
        return BOOL_SLTYPE;
    case opAdd:
    case opSub:
        if (!canAddTypes(left, right)) {
            reportInvalidBinaryOp(errors, span, binExpr->op, left, right);
            goto err;
        }
        freeSLType(right);
        return left;
    case opMul:
    case opDiv:
        if (!canMulTypes(left, right)) {
            reportInvalidBinaryOp(errors, span, binExpr->op, left, right);
            goto err;
        }
        freeSLType(right);
        return left;
    case opAnd:
    case opOr:
        if (left.def.raw != &PRIM_BOOL || right.def.raw != &PRIM_BOOL || !typeDimEquals(left, right)) {
            reportInvalidBinaryOp(errors, span, binExpr->op, left, right);
            goto err;
        }
        freeSLType(right);
        return left;
    case opBitAnd:
    case opBitOr:
    case opXor:
    case opShl:
    case opShr:
        if (!canBitManipTypes(left, right)) {
            reportInvalidBinaryOp(errors, span, binExpr->op, left, right);
            goto err;
        }
        freeSLType(right);
        return left;
    case opLeq:
    case opGeq:
    case opLt:
    case opGt: {
        if (!canOrderTypes(left, right)) {
            reportInvalidBinaryOp(errors, span, binExpr->op, left, right);
            goto err;
        }
        freeSLType(left);
        freeSLType(right);
        return BOOL_SLTYPE;
    }
    }
    __builtin_unreachable();
err:
    freeSLType(left);
    freeSLType(right);
    return ERR_SLTYPE;
}

static SLType checkVar(Array* errors, const Var* var) {
    if (var->decl == NULL) {
        return ERR_SLTYPE;
    } else {
        return typeToSLType(var->decl->type);
    }
}

int32_t typeFlatSize(Array dimensions) {
    size_t dim = 1;
    arr_iter(int32_t, dimensions, i, d, dim *= *d);
    assert(dim < (1ul << 31)); // int32_t max
    return dim;
}

static SLType checkFnCall(Array* errors, const FnCall* fnCall) {
    if (fnCall->def.raw == NULL) {
        return ERR_SLTYPE;
    }
    if (isPrim(fnCall->def.raw)) {
        // since typeof(size) == int32_t is the type of the dimensions array, do not change.
        int32_t size = 0;
        bool paramError = false;
        TypeDef typeDef = (TypeDef) { .prim = fnCall->def.prim };

        arr_iter(Param, fnCall->params, i, param, {
            SLType exprType = checkExpr(errors, param->expr);
            if (isErrType(exprType)) {
                paramError = true;
                continue;
            }
            if (!typeBaseEquals(exprType.def, typeDef)) {
                Error error = mkError(
                    param->span,
                    "Array function parameter mismatch: expected '%s' or array of '%s', found '%s'.",
                    fnCall->def.prim->name, typeBaseString(exprType.def));
                arr_push(errors, error);
            }
            size += typeFlatSize(exprType.dimensions);
            freeSLType(exprType);
        });
        // TODO: also allow returning matrices (maybe restrict syntax to T[](arg1, arg2, arg3)
        //     and T[][N](arg1, arg2, arg3) for vector and matrix respectively?)
        //     currently even matrices are flattened.
        return paramError ? ERR_SLTYPE : (SLType) {
            .def.prim = fnCall->def.prim,
            // FIXME: this array (from arr_one) is never freed since SLType.dimensions is assumed to be non-owned
            .dimensions = size > 1 ? arr_one(size) : arr_empty,
        };
    } else {
        arr_iter(Param, fnCall->params, i, param, {
            SLType exprType = checkExpr(errors, param->expr);
            if (param->arg == NULL) {
                freeSLType(exprType);
                continue;
            }
            SLType argType = typeToSLType(param->arg->type);
            if (isErrType(argType)) {
                freeSLType(exprType);
                continue;
            }
            checkTypeEquals(errors, "Parameter", param->expr->span, exprType, argType);
            freeSLType(exprType);
            freeSLType(argType);
        });
        return typeToSLType(fnCall->def.fn->returnType);
    }
}

static SLType checkConstruct(Array* errors, const Construct* construct) {
    arr_iter(Prop, construct->props, i, prop, {
        SLType exprType = checkExpr(errors, prop->expr);
        if (prop->field == NULL) {
            continue;
        }
        SLType argType = typeToSLTypeView(prop->field->type);
        if (!isErrType(argType)) {
            checkTypeEquals(errors, "Property", prop->expr->span, exprType, argType);
        }
        freeSLType(exprType);
    });
    if (construct->struc == NULL) {
        return ERR_SLTYPE;
    }
    return (SLType) {
        .def.struc = construct->struc,
        .dimensions = arr_empty,
    };
}

static SLType checkMember(Array* errors, const MemberExpr* member) {
    SLType type = checkExpr(errors, member->expr);

    if (isErrType(type)) {
        return ERR_SLTYPE;
    }
    if (isTypeArray(type)) {
        // TODO: array of primitive types allows .xyzw .rgb .uv (splat) access

        char* typeS = typeString(type);
        Error error = mkError(
            member->span,
            "Array member access: array type '%s' does not have member '%s'.",
            typeS, member->member.name);
        free(typeS);
        arr_push(errors, error);
        goto err;
    }
    // should be non-null, otherwise we would have gotten an error in checkExpr(member->expr)
    assert(type.def.raw != NULL);

    // NOTE: do primitive types float and int allow .xxxx splatting?
    if (isPrim(type.def.raw)) {
        Span span = member->expr->span;
        Error error = mkError(
            span,
            "Scalar member access: scalar type %s does not have members.",
            type.def.prim->name);
        arr_push(errors, error);
        goto err;
    }
    const Struct* struc = type.def.struc;
    arr_iter(Field, struc->fields, i, field, {
        if (strcmp(field->name.name, member->member.name) == 0) {
            freeSLType(type);
            return typeToSLType(field->type);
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
    freeSLType(type);
    return ERR_SLTYPE;
}

static SLType checkIndex(Array* errors, const IndexExpr* index) {
    SLType type = checkExpr(errors, index->expr);

    if (isErrType(type)) {
        return ERR_SLTYPE;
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
        return ERR_SLTYPE;
    }
    // return element type
    Array dimensions = arr_extract(int32_t, type.dimensions, 1, type.dimensions.size);
    freeSLType(type);
    return (SLType) { .def = type.def, .dimensions = dimensions };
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

static SLType checkRepeat(Array* errors, const Repeat* repeat) {
    SLType type = checkExpr(errors, repeat->expr);
    if (isErrType(type)) {
        return ERR_SLTYPE;
    }
    int32_t count = repeat->count;
    return (SLType) {
        .def = type.def,
        .dimensions = arr_add_front(type.dimensions, count),
    };
}

static SLType checkUnaryExpr(Array* errors, const UnaryExpr* unary) {
    SLType type = checkExpr(errors, unary->expr);
    if (isErrType(type)) {
        return ERR_SLTYPE;
    }
    switch (unary->op) {
    case opNeg:
        if (!isPrimSigned(type.def.raw)) {
            reportInvalidUnaryOp(errors, unary->span, unary->op, type);
            goto err;
        }
        return type;
    case opNot:
        if (type.def.raw != &PRIM_BOOL) {
            reportInvalidUnaryOp(errors, unary->span, unary->op, type);
            // cannot predict array dimensionality on error
            goto err;
        }
        return type;
    case opFlip:
        if (!isPrimInteger(type.def.raw)) {
            reportInvalidUnaryOp(errors, unary->span, unary->op, type);
            goto err;
        }
        return type;
    }
    __builtin_unreachable();
err:
    freeSLType(type);
    return ERR_SLTYPE;
}

static SLType checkExpr(Array* errors, const Expr* expr) {
    switch (expr->kind) {
    case exNothing:
        return NO_TYPE_SLTYPE;
    case exInt:
        return UINT_SLTYPE;
    case exFloat:
        return FLOAT_SLTYPE;
    case exBool:
        return BOOL_SLTYPE;
    case exVar:
        return checkVar(errors, &expr->var);
    case exFnCall:
        return checkFnCall(errors, &expr->fnCall);
    case exConstruct:
        return checkConstruct(errors, &expr->construct);
    case exBinary:
        return checkBinaryExpr(errors, &expr->binary);
    case exMember:
        return checkMember(errors, &expr->member);
    case exIndex:
        return checkIndex(errors, &expr->index);
    case exRepeat:
        return checkRepeat(errors, &expr->repeat);
    case exUnary:
        return checkUnaryExpr(errors, &expr->unary);
    }
}

static void checkVarDecl(Array* errors, const VarDecl* varDecl) {
    SLType varType = checkExpr(errors, &varDecl->expr);
    if (isErrType(varType)) {
        return;
    }
    SLType exprType = typeToSLType(varDecl->var.type);
    if (isErrType(exprType)) {
        freeSLType(varType);
        return;
    }
    checkTypeEquals(errors, "Variable declaration", varDecl->span, exprType, varType);
    freeSLType(varType);
    freeSLType(exprType);
}

void reportInvalidAssignment(Array* errors, Span span, AssignOp op, SLType varType, SLType exprType) {
    char* varTypeS = typeString(varType);
    char* exprTypeS = typeString(exprType);
    Error error = mkError(
        span,
        "Invalid assignment: cannot do '%s' %s '%s'.",
        varTypeS, assignOpString(op), exprTypeS);
    arr_push(errors, error);
}

static void checkAssign(Array* errors, const Assign* assign) {
    SLType exprType = checkExpr(errors, &assign->expr);
    if (isErrType(exprType)) {
        return;
    }
    if (assign->var == NULL) {
        freeSLType(exprType);
        return;
    }
    SLType varType = typeToSLType(assign->var->type);
    if (isErrType(varType)) {
        freeSLType(exprType);
        return;
    }
    switch (assign->op) {
    case assNormal:
        checkTypeEquals(errors, "Assignment", assign->span, exprType, varType);
        goto free;
    case assAdd:
    case assSub:
        if (!canAddTypes(exprType, varType)) {
            reportInvalidAssignment(errors, assign->span, assign->op, varType, exprType);
        }
        goto free;
    case assMul:
    case assDiv:
        if (!canMulTypes(exprType, varType)) {
            reportInvalidAssignment(errors, assign->span, assign->op, varType, exprType);
        }
        goto free;
    }
    __builtin_unreachable();
free:
    freeSLType(exprType);
    freeSLType(varType);
}

static void checkReturn(Array* errors, const SLType returnType, const Return* returnStmt) {
    SLType exprType = checkExpr(errors, &returnStmt->expr);
    if (isErrType(exprType)) {
        return;
    }
    Span span = returnStmt->expr.kind == exNothing ? returnStmt->span : returnStmt->expr.span;
    checkTypeEquals(errors, "Return", span, exprType, returnType);
    freeSLType(exprType);
}

static void checkStmt(Array* errors, const SLType returnType, const Stmt* stmt);

void checkCondition(Array* errors, const Expr* condition) {
    SLType type = checkExpr(errors, condition);
    if (type.def.raw != &PRIM_BOOL) {
        Error error = mkError(
            condition->span,
            "Invalid condition: expected boolean, found '%s'",
            typeString(type));
        arr_push(errors, error);
    }
}

static void checkForLoop(Array* errors, const SLType returnType, const ForLoop* forLoop) {
    checkVarDecl(errors, &forLoop->decl);
    checkCondition(errors, &forLoop->cond);
    checkAssign(errors, &forLoop->step);
    arr_iter(Stmt, forLoop->stmts, i, stmt, {
        checkStmt(errors, returnType, arr_get(Stmt, forLoop->stmts, i));
    });
}

static void checkIfStmt(Array* errors, const SLType returnType, const IfStmt* ifStmt) {
    checkCondition(errors, &ifStmt->cond);
    arr_iter(Stmt, ifStmt->stmts, i, stmt, {
        checkStmt(errors, returnType, arr_get(Stmt, ifStmt->stmts, i));
    });
}

static void checkStmt(Array* errors, const SLType returnType, const Stmt* stmt) {
    switch (stmt->kind) {
    case stExpr:
        freeSLType(checkExpr(errors, &stmt->expr));
        return;
    case stVarDecl:
        return checkVarDecl(errors, &stmt->varDecl);
    case stAssign:
        return checkAssign(errors, &stmt->assign);
    case stReturn:
        return checkReturn(errors, returnType, &stmt->returnStmt);
    case stIfStmt:
        return checkIfStmt(errors, returnType, &stmt->ifStmt);
    case stForLoop:
        return checkForLoop(errors, returnType, &stmt->forLoop);
    }
}

static void checkFunction(Array* errors, const Function* function) {
    // NOTE: early exit if there are arg / returnType errors?

    SLType returnType = typeToSLTypeView(function->returnType);

    arr_iter(Stmt, function->stmts, i, stmt, {
        checkStmt(errors, returnType, stmt);
    });
}

// TODO: check that constant.expr is evaluatable at compile-time

// Returns an array of Errors.
Array checkTypes(File* file) {
    Array errors = arr_empty;

    arr_iter(Function, file->functions.array, i, function, {
        checkFunction(&errors, function);
    });
    checkFunction(&errors, &file->main);
    return errors;
}
