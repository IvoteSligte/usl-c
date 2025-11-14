// glsl preprocessing pass
#include "format.h"
#include "glsl.h"
#include "make_ast.h"
#include "span.h"
#include <assert.h>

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

bool fnReturnChanged(const Function* function) {
    Type type = function->returnType;
    return !isPrimPtr(type.def.raw) && strEndsWith(type.def.struc->name.name, "_return_");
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
    switch (expr->kind) {
    case exNothing:
    case exInt:
    case exFloat:
    case exBool:
    case exVar:
        return;
    case exFnCall: {
        FnCall* fnCall = &expr->fnCall;
        if (!isPrimPtr(fnCall->def.raw) && fnReturnChanged(fnCall->def.fn)) {
            *expr = mkMemberExpr(NO_SPAN, *expr, mkIdent(NO_SPAN, strdup("o")));
        }
        return;
    }
    case exConstruct: {
        arr_iter(Prop, expr->construct.props, i, prop, ppExpr(prop->expr));
        return;
    }
    case exBinary: {
        ppExpr(expr->binary.left);
        ppExpr(expr->binary.right);
        return;
    }
    case exMember:
        return ppExpr(expr->member.expr);
    case exIndex:
        return ppExpr(expr->index.expr);
    case exRepeat:
        return ppExpr(expr->repeat.expr);
    case exUnary:
        return ppExpr(expr->unary.expr);
    }
}

// Processes a statement in a function body, specifically one whose return type may have changed.
// If it has not changed, newReturnName == NULL, otherwise it is the name of the new return type.
void ppStmt(const Struct* newReturnType, Stmt* stmt);

void ppIfStmt(const Struct* newReturnType, IfStmt* ifStmt) {
    arr_iter(Stmt, ifStmt->stmts, i, stmt, {
        ppStmt(newReturnType, stmt);
    });
}

void ppForLoop(const Struct* newReturnType, ForLoop* forLoop) {
    arr_iter(Stmt, forLoop->stmts, i, stmt, {
        ppStmt(newReturnType, stmt);
    });
}

void ppStmt(const Struct* newReturnType, Stmt* stmt) {
    switch (stmt->kind) {
    case stExpr:
        return ppExpr(&stmt->expr);
    case stVarDecl:
        return ppExpr(&stmt->varDecl.expr);
    case stAssign:
        return ppExpr(&stmt->assign.expr);
    case stIfStmt:
        return ppIfStmt(newReturnType, &stmt->ifStmt);
    case stForLoop:
        return ppForLoop(newReturnType, &stmt->forLoop);
    case stReturn: {
        ppExpr(&stmt->returnStmt.expr);
        if (newReturnType != NULL) {
            Prop prop = mkProp(NO_SPAN, (Ident) {}, stmt->returnStmt.expr);
            prop.field = NULL; // glsl does not access .field
            Expr expr = mkConstruct(NO_SPAN, (Ident) {}, arr_one(prop));
            expr.construct.struc = newReturnType; // name has already been resolved at this stage
            stmt->returnStmt.expr = expr;
        }
        return;
    }
    }
}

void ppFunctionBody(Function* function) {
    const Struct* newReturnType = fnReturnChanged(function)
        ? function->returnType.def.struc
        : NULL;
    // update all function calls that depend on newly added structs
    arr_iter(Stmt, function->stmts, i, stmt, {
        ppStmt(newReturnType, stmt);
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
