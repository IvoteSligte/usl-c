#include "array.h"
#include "ast.h"

void desugarParam(const DefMap* defMap, Param* param) {
    if (param->named) {
        // TODO:
    }
}

void desugarFnCall(const DefMap* defMap, FnCall* fnCall) {
    // TODO:
}

void desugarExpr(const DefMap* defMap, Expr* expr) {
    if (expr->kind == exFnCall) {
        desugarFnCall(&expr->fnCall);
    }
}

void desugarConstant(const DefMap* defMap, Constant* constant) {
    desugarExpr(&constant->expr);
}

void desugarFile(const DefMap* defMap, File* file) {
    arr_foreach(Constant, defMap, file->constants.array, desugarConstant);
}
