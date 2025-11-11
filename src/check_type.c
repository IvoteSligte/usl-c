#include "check.h"
#include "error.h"
#include "format.h"
#include "prim.h"
#include <assert.h>

// A SpanLess Type
typedef struct {
    TypeDef def;
    // Array of int32_t
    // dimensions.size == 0 for a scalar
    Array dimensions;
} SLType;

const SLType ERR_SLTYPE = { .def.raw = NULL, .dimensions = arr_empty };
const SLType NO_TYPE_SLTYPE = { .def.prim = &PRIM_NO_TYPE, .dimensions = arr_empty };
const SLType BOOL_SLTYPE = { .def.prim = &PRIM_BOOL, .dimensions = arr_empty };
const SLType INT_SLTYPE = { .def.prim = &PRIM_INT, .dimensions = arr_empty };
const SLType UINT_SLTYPE = { .def.prim = &PRIM_UINT, .dimensions = arr_empty };
const SLType FLOAT_SLTYPE = { .def.prim = &PRIM_FLOAT, .dimensions = arr_empty };

SLType typeToSLType(Type type) {
    return (SLType) {
        .def = type.def,
        .dimensions = type.dimensions,
    };
}

bool isErrType(SLType type) {
    return type.def.raw == NULL;
}

bool int32ArrayEquals(Array left, Array right) {
    if (left.size != right.size) {
        return false;
    }
    for (size_t i = 0; i < left.size; i++) {
        int32_t ldim = *arr_get(int32_t, left, i);
        int32_t rdim = *arr_get(int32_t, right, i);
        if (ldim != rdim) {
            return false;
        }
    }
    return true;
}

bool typeEquals(SLType left, SLType right) {
    // name resolution in check_def.c has made all equal scalar types point to the same parent
    return (left.def.raw == right.def.raw) && int32ArrayEquals(left.dimensions, right.dimensions);
}

bool isTypeArray(SLType type) {
    return type.dimensions.size > 0;
}

bool canTypeCoerceTo(SLType sub, SLType super) {
    if (!isTypeArray(sub) || int32ArrayEquals(sub.dimensions, super.dimensions)) {
        if (isPrim(sub.def.raw) && isPrim(super.def.raw)) {
            return canPrimCoerceTo(sub.def.prim, super.def.prim);
        } else if (sub.def.struc == super.def.struc) {
            return true;
        }
    }
    return false;
}

// Returns true if one of the types can be coerced to the other.
bool canTypesCoerce(SLType left, SLType right) {
    return canTypeCoerceTo(left, right) || canTypeCoerceTo(right, left);
}

// Returns a string representation of this type.
char* typeString(SLType type) {
    char* s = strdup(isPrim(type.def.raw) ? type.def.prim->name : type.def.struc->name.name);

    for (size_t i = 0; i < type.dimensions.size; i++) {
        char* newS = strFormat("%s[%i]", s, arr_get(int32_t, type.dimensions, i));
        free(s);
        s = newS;
    }
    return s;
}

bool checkCanCoerceType(Array* errors, const char* errPrefix, Span span, SLType srcType, SLType dstType) {
    bool valid = canTypeCoerceTo(srcType, dstType);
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
    arr_push(errors, error);
}

// Returns true if the given types support + - * / arithmetic operators.
// This technically extends to comparison operators as well.
bool canDoArithOnTypes(SLType left, SLType right) {
    return canTypesCoerce(left, right) && isPrimNumeric(left.def.raw);
}

static SLType checkBinaryExpr(Array* errors, const BinaryExpr* binExpr) {
    Span span = joinSpans(binExpr->left->span, binExpr->right->span);
    SLType left = checkExpr(errors, binExpr->left);
    SLType right = checkExpr(errors, binExpr->right);
    bool error = isErrType(left) || isErrType(right);

    switch (binExpr->op) {
    case opEq:
    case opNeq:
        if (!error && !canTypesCoerce(left, right)) {
            reportInvalidBinaryOp(errors, span, binExpr->op, left, right);
        }
        return BOOL_SLTYPE;
    case opAdd:
    case opSub:
    case opMul:
    case opDiv:
        if (!error && !canDoArithOnTypes(left, right)) {
            reportInvalidBinaryOp(errors, span, binExpr->op, left, right);
        }
        if (isErrType(left)) {
            return right;
        } else {
            return left;
        }
    case opAnd:
    case opOr:
        if (!error && (left.def.raw != &PRIM_BOOL || right.def.raw != &PRIM_BOOL)) {
            reportInvalidBinaryOp(errors, span, binExpr->op, left, right);
        }
        return BOOL_SLTYPE;
    case opBitAnd:
    case opBitOr:
    case opXor:
    case opShl:
    case opShr:
        if (!error && (!isPrimInteger(left.def.raw) || !isPrimInteger(right.def.raw) || (left.def.raw != right.def.raw))) {
            reportInvalidBinaryOp(errors, span, binExpr->op, left, right);
        }
        if (isErrType(left) && isErrType(right)) {
            return UINT_SLTYPE;
        } else if (isErrType(left)) {
            return right;
        } else {
            return left;
        }
    case opLeq:
    case opGeq:
    case opLt:
    case opGt: {
        if (!error && !canDoArithOnTypes(left, right)) {
            reportInvalidBinaryOp(errors, span, binExpr->op, left, right);
        }
        return BOOL_SLTYPE;
    }
    }
}

static SLType checkVar(Array* errors, const Var* var) {
    if (var->decl == NULL) {
        return ERR_SLTYPE;
    } else {
        return typeToSLType(var->decl->type);
    }
}

static SLType checkFnCall(Array* errors, const FnCall* fnCall) {
    arr_iter(Param, fnCall->params, i, param, {
        Param* param = arr_get(Param, fnCall->params, i);
        SLType exprType = checkExpr(errors, param->expr);
        if (param->arg == NULL) {
            continue;
        }
        SLType argType = typeToSLType(param->arg->type);
        if (!isErrType(argType)) {
            checkCanCoerceType(errors, "Parameter", param->expr->span, exprType, argType);
        }
    });
    if (fnCall->def.raw == NULL) {
        return ERR_SLTYPE;
    }
    if (isPrim(fnCall->def.raw)) {
        return (SLType) {
            .def = fnCall->def.prim,
            .dimensions = arr_empty,
        };
    } else {
        return typeToSLType(fnCall->def.fn->returnType);
    }
}

static SLType checkConstruct(Array* errors, const Construct* construct) {
    arr_iter(Prop, construct->props, i, prop, {
        SLType exprType = checkExpr(errors, prop->expr);
        if (prop->field == NULL) {
            continue;
        }
        SLType argType = typeToSLType(prop->field->type);
        if (!isErrType(argType)) {
            checkCanCoerceType(errors, "Property", prop->expr->span, exprType, argType);
        }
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
        return ERR_SLTYPE;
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
        return ERR_SLTYPE;
    }
    const Struct* struc = type.def.struc;
    for (size_t i = 0; i < struc->fields.size; i++) {
        Field* field = arr_get(Field, struc->fields, i);
        if (strcmp(field->name.name, member->member.name) == 0) {
            return typeToSLType(field->type);
        }
    }
    // field not found
    Span span = member->expr->span;
    Error error = mkError(
        span,
        "Undefined field: '%s' is not a field of struct '%s'.",
        member->member.name, struc->name.name);
    arr_push(errors, error);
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
        return ERR_SLTYPE;
    }
    // return element type
    return (SLType) {
        .def = type.def,
        .dimensions = arr_view(int32_t, type.dimensions, 1, type.dimensions.size),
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
    arr_push(errors, error);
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
            return ERR_SLTYPE;
        }
        return type;
    case opNot:
        if (type.def.raw != &PRIM_BOOL) {
            reportInvalidUnaryOp(errors, unary->span, unary->op, type);
        }
        return BOOL_SLTYPE;
    case opFlip:
        if (!isPrimInteger(type.def.raw)) {
            reportInvalidUnaryOp(errors, unary->span, unary->op, type);
            return ERR_SLTYPE;
        }
        return type;
    }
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
        return;
    }
    checkCanCoerceType(errors, "Variable declaration", varDecl->span, exprType, varType);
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
        return;
    }
    SLType varType = typeToSLType(assign->var->type);
    if (isErrType(varType)) {
        return;
    }
    if (assign->op == assNormal) {
        checkCanCoerceType(errors, "Assignment", assign->span, exprType, varType);
    } else if (!canDoArithOnTypes(varType, exprType)) {
        // + - * /
        reportInvalidAssignment(errors, assign->span, assign->op, varType, exprType);
    }
}

static void checkReturn(Array* errors, const SLType returnType, const Return* returnStmt) {
    SLType exprType = checkExpr(errors, &returnStmt->expr);
    if (isErrType(exprType)) {
        return;
    }
    Span span = returnStmt->expr.kind == exNothing ? returnStmt->span : returnStmt->expr.span;
    checkCanCoerceType(errors, "Return", span, exprType, returnType);
}

static void checkStmt(Array* errors, const SLType returnType, const Stmt* stmt);

void checkCondition(Array* errors, const Expr* condition) {
    SLType type = checkExpr(errors, condition);
    if (!typeEquals(type, BOOL_SLTYPE)) {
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
        checkExpr(errors, &stmt->expr);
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

    SLType returnType = typeToSLType(function->returnType);

    arr_iter(Stmt, function->stmts, i, stmt, {
        checkStmt(errors, returnType, stmt);
    });
}

// NOTE: maybe arrays should have a virtual .size field?
// NOTE: idea: for i in 0 to 10

// NOTE: buffers in GLSL always need a block { fields }, but they don't in US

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
