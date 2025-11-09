// glsl preprocessing pass
#include "format.h"
#include "glsl.h"
#include "make_ast.h"
#include "span.h"
#include <assert.h>

// TODO: somehow handle arrays with dimensions that are zero or one-valued
//     probably in check_type.c? (for return type, can just may zero-valued to void)
//     most likely zero-sized types (also empty structs) should not be allowed

// TODO: disallow trailing underscores in identifiers so that generated names can use
//     trailing underscores and be sure there will be no name collisions

bool strEndsWith(const char* str, const char* suffix) {
    size_t strLen = strlen(str);
    size_t suffixLen = strlen(suffix);

    if (suffixLen > strLen) {
        return false;
    } else {
        return strcmp(str + (strLen - suffixLen), suffix) == 0;
    }
}

// Returns false if TYPE is not convertable to a GLSL primitive type.
bool isGLSLPrim(Type type) {
    if (!isPrim(type.def.raw)) {
        return NULL;
    }
    if (strcmp(type.def.prim->name, PRIM_NO_TYPE.name)) {
        return true;
    }
    Prim prim = *type.def.prim;
    assert(strlen(prim.name) == 1);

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

void ppFunctionHeader(Array* auxStructs, Function* function) {
    // primitive types and non-arrays do not need wrappers
    if (isGLSLPrim(function->returnType) || !isArray(function->returnType)) {
        return;
    }
    // need to create a new struct type to hold the function return value
    // since GLSL does not allow arrays as return types
    char* typeName = strFormat("%s_return_", function->name.name);
    Struct wrapper = mkStruct(NO_SPAN,
        mkIdent(NO_SPAN, typeName),
        arr_one(mkTypedVar(NO_SPAN,
            mkIdent(NO_SPAN, strdup("o")),
            function->returnType)));

    size_t index = auxStructs->size;
    arr_push(auxStructs, wrapper);
    // returnType moved to wrapper, can overwrite
    function->returnType.dimensions = arr_empty;
    // make sure pointer points to the array element on the heap
    function->returnType.def.struc = arr_get(Struct, *auxStructs, index);
}

void ppExpr(Expr* expr) {
    if (expr->kind == exFnCall) {
        FnCall* fnCall = &expr->fnCall;
        Type type = fnCall->def.fn->returnType;
        printf("FNCALL(%s)\n", fnCall->def.fn->name.name);
        // printf("RETURN(%s)\n", type.def.struc->name.name);
        if (!isPrim(type.def.raw) && strEndsWith(type.def.struc->name.name, "_return_")) {
            *expr = mkMemberExpr(NO_SPAN, *expr, mkIdent(NO_SPAN, "o"));
        }
    }
}

void ppStmt(Stmt* stmt);

void ppForLoop(ForLoop* forLoop) {
    arr_iter(Stmt, forLoop->stmts, i, stmt, {
        ppStmt(stmt);
    });
}

void ppStmt(Stmt* stmt) {
    switch (stmt->kind) {
    case stExpr:
        return ppExpr(&stmt->expr);
    case stForLoop:
        return ppForLoop(&stmt->forLoop);
    case stVarDecl:
        return ppExpr(&stmt->varDecl.expr);
    case stAssign:
        return ppExpr(&stmt->assign.expr);
    case stReturn:
        return ppExpr(&stmt->returnStmt.expr);
    }
}

void ppFunctionBody(Function* function) {
    // update all function calls that depend on newly added structs
    arr_iter(Stmt, function->stmts, i, stmt, {
        ppStmt(stmt);
    });
}

Array glslPPFile(File* file) {
    Array auxStructs = arr_empty;

    arr_iter(Function, file->functions.array, i, function, {
        ppFunctionHeader(&auxStructs, function);
    });
    arr_iter(Function, file->functions.array, i, function, {
        ppFunctionBody(function);
    });
    return auxStructs;
}
