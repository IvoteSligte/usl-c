// glsl preprocessing pass
#include "format.h"
#include "glsl.h"
#include "hashmap.h"
#include "make_ast.h"
#include "span.h"

typedef struct {
} Nothing;

HASHMAP_DECLARE_STRING(ChangedFnSet, changed_fn_set, Nothing);
HASHMAP_DEFINE_STRING(ChangedFnSet, changed_fn_set, Nothing);

typedef struct {
    ChangedFnSet changedFnSet;
    Array auxStructs;
} Env;

// TODO: flatten arrays and substitute GLSL primitive types here

// NOTE: probably want to map booleans to integers when interfacing with the CPU
//     through buffers, since their representation is implementation-specific otherwise

// TODO: somehow handle arrays with dimensions that are zero or one-valued or negative
//     probably in check_type.c? (for return type, can just may zero-valued to void)
//     most likely zero-sized types (also empty structs) should not be allowed

bool strEndsWith(const char* str, const char* suffix) {
    size_t strLen = strlen(str);
    size_t suffixLen = strlen(suffix);

    if (suffixLen > strLen) {
        return false;
    } else {
        return strcmp(str + (strLen - suffixLen), suffix) == 0;
    }
}

// TODO: map operations on types that are not glsl primitives to loops

// Returns false if TYPE is not convertable to a GLSL primitive type.
bool isGLSLPrim(Type type) {
    if (!isPrimPtr(type.def.raw)) {
        return NULL;
    }
    if (strcmp(type.def.prim->name, PRIM_NO_TYPE.name)) {
        return true;
    }
    Prim prim = *type.def.prim;

    // scalar
    if (type.dimensions.size == 0) {
        return true;
    }
    // vector
    if (type.dimensions.size == 1) {
        int32_t dim = *arr_get(int32_t, type.dimensions, 0);
        return dim >= 2 && dim <= 4;
    }
    // matrix
    if (type.dimensions.size == 2) {
        int32_t dim1 = *arr_get(int32_t, type.dimensions, 0);
        int32_t dim2 = *arr_get(int32_t, type.dimensions, 1);
        return (dim1 >= 2 && dim1 <= 4)
            && (dim2 >= 2 && dim2 <= 4);
    }
    // tensor (higher-dimensional than matrix)
    return false;
}

bool isArray(Type type) {
    return type.dimensions.size > 0;
}

bool isSpecialReturnType(TypeDef def) {
    return !isPrimPtr(def.raw) && strEndsWith(def.struc->name.name, "_return_");
}

// Processes a statement in a function body, specifically one whose return type may have changed.
// If it has not changed, newReturnName == NULL, otherwise it is the name of the new return type.
void ppStmt(const Env* env, const Struct* newReturnType, Stmt* stmt);

static const char* const RETURN_TYPE_OUTPUT_FIELD = "o";

void ppFunction(Env* env, Function* function) {
    const Struct* newReturnType = NULL;

    // primitive types and non-arrays do not need wrappers
    if (!isGLSLPrim(function->returnType) && isArray(function->returnType)) {
        // need to create a new struct type to hold the function return value
        // since GLSL does not allow arrays as return types
        char* typeName = strFormat("%s_return_", function->name.name);
        Struct wrapper = mkStruct(NO_SPAN,
            mkIdent(NO_SPAN, typeName),
            arr_one(mkTypedVar(NO_SPAN,
                mkIdent(NO_SPAN, (char*)RETURN_TYPE_OUTPUT_FIELD),
                function->returnType)));

        arr_push(&env->auxStructs, wrapper);
        newReturnType = arr_last(Struct, env->auxStructs);
        function->returnType.name = wrapper.name;
        // returnType moved to wrapper, can overwrite
        function->returnType.dimensions = arr_empty;
        // make sure pointer points to the array element on the heap
        function->returnType.def.struc = newReturnType;
        changed_fn_set_insert(&env->changedFnSet, function->name.name, (Nothing) {});
    }
    // update all function calls and returns that depend on newly added structs
    arr_iter(Stmt, function->stmts, i, stmt, {
        ppStmt(env, newReturnType, stmt);
    });
}

void ppExpr(const Env* env, Expr* expr) {
    switch (expr->kind) {
    case exNothing:
    case exInt:
    case exFloat:
    case exBool:
    case exVar:
        return;
    case exFnCall: {
        FnCall* fnCall = &expr->fnCall;
        if (changed_fn_set_has(&env->changedFnSet, fnCall->name.name)) {
            *expr = mkMemberExpr(NO_SPAN, *expr, mkIdent(NO_SPAN, (char*)RETURN_TYPE_OUTPUT_FIELD));
        }
        return;
    }
    case exConstruct: {
        arr_iter(Prop, expr->construct.props, i, prop, ppExpr(env, prop->expr));
        return;
    }
    case exBinary: {
        ppExpr(env, expr->binary.left);
        ppExpr(env, expr->binary.right);
        return;
    }
    case exMember:
        return ppExpr(env, expr->member.expr);
    case exIndex:
        return ppExpr(env, expr->index.expr);
    case exRepeat:
        return ppExpr(env, expr->repeat.expr);
    case exUnary:
        return ppExpr(env, expr->unary.expr);
    }
}

void ppIfStmt(const Env* env, const Struct* newReturnType, IfStmt* ifStmt) {
    arr_iter(Stmt, ifStmt->stmts, i, stmt, {
        ppStmt(env, newReturnType, stmt);
    });
}

void ppForLoop(const Env* env, const Struct* newReturnType, ForLoop* forLoop) {
    arr_iter(Stmt, forLoop->stmts, i, stmt, {
        ppStmt(env, newReturnType, stmt);
    });
}

void ppStmt(const Env* env, const Struct* newReturnType, Stmt* stmt) {
    switch (stmt->kind) {
    case stExpr:
        return ppExpr(env, &stmt->expr);
    case stVarDecl:
        return ppExpr(env, &stmt->varDecl.expr);
    case stAssign:
        return ppExpr(env, &stmt->assign.expr);
    case stIfStmt:
        return ppIfStmt(env, newReturnType, &stmt->ifStmt);
    case stForLoop:
        return ppForLoop(env, newReturnType, &stmt->forLoop);
    case stReturn: {
        ppExpr(env, &stmt->returnStmt.expr);
        if (newReturnType != NULL) {
            Prop prop = mkProp(
                NO_SPAN,
                (Ident) { .span = NO_SPAN, .name = strdup(RETURN_TYPE_OUTPUT_FIELD) },
                stmt->returnStmt.expr);
            Expr expr = mkConstruct(
                NO_SPAN,
                (Ident) { .span = NO_SPAN, .name = newReturnType->name.name },
                arr_one(prop));
            stmt->returnStmt.expr = expr;
        }
        return;
    }
    }
}

Array glslPPFile(File* file) {
    Env env = { .changedFnSet = { 0 }, .auxStructs = arr_empty };

    arr_iter(Function, file->functions.array, i, function, {
        ppFunction(&env, function);
    });
    changed_fn_set_free(&env.changedFnSet);
    return env.auxStructs;
}
