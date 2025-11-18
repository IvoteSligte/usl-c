// glsl preprocessing pass
#include "../format.h"
#include "../glsl.h"
#include "../make_ast.h"
#include "../prim.h"
#include "../span.h"
#include <hashmap.h>

#define max(a, b) ({\
    __typeof__ (a) _a = (a); \
    __typeof__ (b) _b = (b); \
    _a > _b ? _a : _b; })

typedef struct {
} Nothing;

HASHMAP_DECLARE_STRING(ChangedFnSet, changed_fn_set, Nothing);
HASHMAP_DEFINE_STRING(ChangedFnSet, changed_fn_set, Nothing);

typedef struct {
    ChangedFnSet changedFnSet;
    Array* structs;
} Env;

// TODO: flatten arrays and substitute GLSL primitive types here

// NOTE: probably want to map booleans to integers when interfacing with the CPU
//     through buffers, since their representation is implementation-specific otherwise

// TODO: somehow handle arrays with dimensions that are zero or one-valued or negative
//     probably in check_type.c? (for return type, can just may zero-valued to void)
//     most likely zero-sized types (also empty structs) should not be allowed

bool isArray(Type type) {
    return type.dimensions.size > 0;
}

// TODO: map operations on types that are not glsl primitives to loops

// Returns false if TYPE is an array and not convertable to a GLSL primitive type.
bool isGLSLScalar(Type type) {
    const Prim* prim = getPrim(type.name.name);
    if (prim == NULL) {
        return !isArray(type);
    }
    if (prim == &PRIM_NO_TYPE) {
        return true;
    }

    // scalar
    if (type.dimensions.size == 0) {
        return true;
    }
    // // vector
    // if (type.dimensions.size == 1) {
    //     int32_t dim = *arr_get(int32_t, type.dimensions, 0);
    //     return dim >= 2 && dim <= 4;
    // }
    // // matrix
    // if (type.dimensions.size == 2) {
    //     int32_t dim1 = *arr_get(int32_t, type.dimensions, 0);
    //     int32_t dim2 = *arr_get(int32_t, type.dimensions, 1);
    //     return (dim1 >= 2 && dim1 <= 4)
    //         && (dim2 >= 2 && dim2 <= 4);
    // }
    // tensor (higher-dimensional than matrix)
    return false;
}

// Processes a statement in a function body, specifically one whose return type may have changed.
// If it has not changed, newReturnName == NULL, otherwise it is the name of the new return type.
void ppStmt(Env* env, Array* stmts, const Struct* newReturnType, Stmt stmt);

void ppFunction(Env* env, Function* function) {
    const Struct* newReturnType = NULL;

    // primitive types and non-arrays do not need wrappers
    if (!isGLSLScalar(function->returnType)) {
        // need to create a new struct type to hold the function return value
        // since GLSL does not allow arrays as return types
        char* wrapperName = strFormat("%s_return_", function->name.name);
        Struct wrapper = mkStruct(NO_SPAN,
            mkIdent(NO_SPAN, strdup(wrapperName)),
            arr_one(mkTypedVar(NO_SPAN,
                mkIdent(NO_SPAN, strdup("o")),
                function->returnType)));

        arr_push(env->structs, wrapper);
        newReturnType = arr_last(Struct, *env->structs);
        function->returnType.name = (Ident) { .span = NO_SPAN, .name = wrapperName };
        // returnType moved to wrapper, can overwrite
        function->returnType.dimensions = arr_empty;
        changed_fn_set_insert(&env->changedFnSet, function->name.name, (Nothing) {});
    }
    // update all function calls and returns that depend on newly added structs
    // as well as desugar array ops
    Array stmts = arr_empty;
    arr_iter(Stmt, function->stmts, i, stmt, {
        ppStmt(env, &stmts, newReturnType, *stmt);
    });
    // array elements are moved to the new STMTS array,
    // so only do a shallow free
    free(function->stmts.data);
    function->stmts = stmts;
}

void ppExpr(Env* env, Array* stmts, Expr* expr);

Expr mkNothingExpr(ExprType type) {
    return (Expr) {
        .span = NO_SPAN,
        .kind = exNothing,
        .type = type,
    };
}

Expr mkVar(char* name) {
    return mkVarExpr(mkIdent(NO_SPAN, name));
}

VarDecl mkTemporary(const char* name, Expr expr) {
    Type type = (Type) {
        .span = NO_SPAN,
        .name = mkIdent(NO_SPAN, strdup(expr.type.name)),
        .dimensions = arr_copy(int32_t, expr.type.dimensions),
    };
    return mkVarDecl(NO_SPAN, mkTypedVar(NO_SPAN, mkIdent(NO_SPAN, strdup(name)), type), expr);
}

VarDecl loopVarDecl(void) {
    Expr zeroExpr = mkIntExpr(NO_SPAN, 0);
    zeroExpr.type = (ExprType) { .name = PRIM_INT.name, .dimensions = arr_empty };
    return mkTemporary("i_", zeroExpr);
}

Expr loopVarExpr(void) {
    // variable i_
    return mkVar(strdup("i_"));
}

Expr loopVarCond(int32_t max) {
    // i_ < max
    return mkBinaryExpr(NO_SPAN, opLt, loopVarExpr(), mkIntExpr(NO_SPAN, max));
}

Assign loopVarStep(void) {
    // i_ += 1
    return mkAssign(NO_SPAN, assAdd, loopVarExpr(), mkIntExpr(NO_SPAN, 1));
}

void push_temporary(Array* stmts, const char* name, Expr expr) {
    Stmt decl = mkVarDeclStmt(NO_SPAN, mkTemporary(name, expr));
    arr_push(stmts, decl);
}

// TODO: component-wise functions that also map to loops
void ppFnCall(Env* env, Array* stmts, Expr* expr) {
    assert(expr->kind == exFnCall);
    FnCall* fnCall = &expr->fnCall;
    arr_iter(Param, fnCall->params, i, param, ppExpr(env, stmts, param->expr));

    if (changed_fn_set_has(&env->changedFnSet, fnCall->name.name)) {
        *expr = mkMemberExpr(NO_SPAN, *expr, mkIdent(NO_SPAN, strdup("o")));
    }
}

// Preprocesses a binary expression, replacing array operations with loops where needed.
// Appends auxiliary statements to env->stmts.
void ppBinaryExpr(Env* env, Array* stmts, Expr* expr) {
    assert(expr->kind == exBinary);
    BinaryExpr* binary = &expr->binary;
    ppExpr(env, stmts, binary->left);
    ppExpr(env, stmts, binary->right);

    // TODO: flatten arrays before this
    assert(binary->left->type.dimensions.size <= 1);
    assert(binary->right->type.dimensions.size <= 1);

    bool leftIsArray = binary->left->type.dimensions.size > 0;
    bool rightIsArray = binary->right->type.dimensions.size > 0;

    // if left or right is an array, then create temporaries for left and right
    if (!leftIsArray && !rightIsArray) {
        return;
    }
    Expr left = *binary->left;
    Expr right = *binary->right;
    free(binary->left); // dealloc box
    free(binary->right); // dealloc box
    int32_t leftDim = leftIsArray ? *arr_first(int32_t, left.type.dimensions) : 0;
    int32_t rightDim = rightIsArray ? *arr_first(int32_t, right.type.dimensions) : 0;

    const Prim* leftPrim = getPrim(left.type.name);
    const Prim* rightPrim = getPrim(right.type.name);

    int32_t arrayDim = max(leftDim, rightDim);
    char* leftName = strFormat("t%i_", stmts->size); // unique temporary ID
    char* rightName = strFormat("t%i_", stmts->size + 1);
    char* outputName = strFormat("t%i_", stmts->size + 2);
    // if both left and right are arrays, then perform the binary operation element-wise
    // if only one is an array, then only index one array
    Expr assignExpr = mkBinaryExpr(NO_SPAN, binary->op,
        leftIsArray ? mkIndexExpr(NO_SPAN, mkVar(leftName), loopVarExpr()) : mkVar(leftName),
        rightIsArray ? mkIndexExpr(NO_SPAN, mkVar(rightName), loopVarExpr()) : mkVar(rightName));
    ExprType outputType = (ExprType) {
        .name = superPrim(leftPrim, rightPrim)->name,
        .dimensions = arr_one(arrayDim)
    };
    Expr outputVar = mkVarExpr(mkIdent(NO_SPAN, strdup(outputName)));
    push_temporary(stmts, leftName, left);
    push_temporary(stmts, rightName, right);
    push_temporary(stmts, outputName, mkNothingExpr(outputType));
    // outputName[i_] = /* operation */
    Stmt loopContent = mkAssignStmt(NO_SPAN, mkAssign(NO_SPAN, assNormal, mkIndexExpr(NO_SPAN, outputVar, loopVarExpr()), assignExpr));
    Stmt loop = mkForLoop(NO_SPAN, loopVarDecl(), loopVarCond(arrayDim), loopVarStep(), arr_one(loopContent));
    arr_push(stmts, loop);
    free(expr->type.dimensions.data);
    *expr = mkVarExpr(mkIdent(NO_SPAN, outputName));
}

void ppExpr(Env* env, Array* stmts, Expr* expr) {
    switch (expr->kind) {
    case exNothing:
    case exInt:
    case exFloat:
    case exBool:
    case exVar:
        return;
    case exFnCall:
        return ppFnCall(env, stmts, expr);
    case exConstruct:;
        arr_iter(Prop, expr->construct.props, i, prop, ppExpr(env, stmts, prop->expr));
        return;
    case exBinary:
        return ppBinaryExpr(env, stmts, expr);
    case exMember:
        return ppExpr(env, stmts, expr->member.expr);
    case exIndex:
        return ppExpr(env, stmts, expr->index.expr);
    case exRepeat:
        return ppExpr(env, stmts, expr->repeat.expr);
    case exUnary:
        return ppExpr(env, stmts, expr->unary.expr);
    default:
        __builtin_unreachable();
    }
}

void ppIfStmt(Env* env, const Struct* newReturnType, IfStmt* ifStmt) {
    Array stmts = arr_empty;
    arr_iter(Stmt, ifStmt->stmts, i, stmt, {
        ppStmt(env, &stmts, newReturnType, *stmt);
    });
    free(ifStmt->stmts.data);
    ifStmt->stmts = stmts;
}

void ppForLoop(Env* env, const Struct* newReturnType, ForLoop* forLoop) {
    // TODO: array op desugaring on forLoop->assign, forLoop->cond, forLoop->step

    Array stmts = arr_empty;
    arr_iter(Stmt, forLoop->stmts, i, stmt, {
        ppStmt(env, &stmts, newReturnType, *stmt);
    });
    free(forLoop->stmts.data);
    forLoop->stmts = stmts;
}

void ppStmt(Env* env, Array* stmts, const Struct* newReturnType, Stmt stmt) {
    switch (stmt.kind) {
    case stExpr:
        ppExpr(env, stmts, &stmt.expr);
        break;
    case stVarDecl:
        ppExpr(env, stmts, &stmt.varDecl.expr);
        break;
    case stAssign:
        ppExpr(env, stmts, &stmt.assign.expr);
        break;
    case stIfStmt:
        ppIfStmt(env, newReturnType, &stmt.ifStmt);
        break;
    case stForLoop:
        ppForLoop(env, newReturnType, &stmt.forLoop);
        break;
    case stReturn: {
        ppExpr(env, stmts, &stmt.returnStmt.expr);
        if (newReturnType != NULL) {
            Prop prop = mkProp(
                NO_SPAN,
                (Ident) { .span = NO_SPAN, .name = strdup("o") },
                stmt.returnStmt.expr);
            Expr expr = mkConstruct(
                NO_SPAN,
                (Ident) { .span = NO_SPAN, .name = strdup(newReturnType->name.name) },
                arr_one(prop));
            stmt.returnStmt.expr = expr;
        }
        break;
    }
    default:
        __builtin_unreachable();
    }
    arr_push(stmts, stmt);
}

void glslPPFile(File* file) {
    Env env = { .changedFnSet = { 0 }, .structs = &file->structs.array };

    arr_iter(Function, file->functions.array, i, function, {
        ppFunction(&env, function);
    });
    changed_fn_set_free(&env.changedFnSet);
}
