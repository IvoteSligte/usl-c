#include "ast.h"
#include "free_ast.h"

// does nothing (no-op)
void noop(void* elem) { }

void freeIdent(Ident* ident) {
    free(ident->name);
}

void freeType(Type* type) {
    freeIdent(&type->name);
    arr_free(int32_t, type->dimensions, noop);
}

void freeParam(Param* param) {
    freeExpr(param->expr);
    free(param->expr); // dealloc box
    if (param->named) {
        freeIdent(&param->name);
    }
}

void freeFnCall(FnCall* fnCall) {
    freeIdent(&fnCall->name);
    arr_free(Param, fnCall->params, freeParam);
}

void freeBinaryExpr(BinaryExpr* binaryExpr) {
    freeExpr(binaryExpr->left);
    freeExpr(binaryExpr->right);
    free(binaryExpr->left); // dealloc box
    free(binaryExpr->right); // dealloc box
}

void freeMemberExpr(MemberExpr* member) {
    freeExpr(member->expr);
    freeIdent(&member->member);
    free(member->expr); // dealloc box
}

void freeNegate(Negate* negate) {
    freeExpr(negate->expr);
    free(negate->expr); // dealloc box
}

void freeExpr(Expr* expr) {
    switch (expr->kind) {
    case exInt:
    case exFloat:
    case exBool:
        return;
    case exVar:
        return freeIdent(&expr->varName);
    case exFnCall:
        return freeFnCall(&expr->fnCall);
    case exBinary:
        return freeBinaryExpr(&expr->binary);
    case exMember:
        return freeMemberExpr(&expr->member);
    case exNegate:
        return freeNegate(&expr->negate);
    }
}

void freeImport(Import* import) {
    freeIdent(&import->name);
}

void freeConstant(Constant* constant) {
    freeIdent(&constant->name);
    freeType(&constant->type);
    freeExpr(&constant->expr);
}

void freeUniform(Uniform* uniform) {
    freeIdent(&uniform->name);
    freeType(&uniform->type);
}

void freeBuffer(Buffer* buffer) {
    freeIdent(&buffer->name);
    freeType(&buffer->type);
}

void freeField(Field* field) {
    freeIdent(&field->name);
    freeType(&field->type);
}

void freeStruct(Struct* struc) {
    freeIdent(&struc->name);
    arr_free(Field, struc->fields, freeField);
}

void freeArg(Arg* arg) {
    freeIdent(&arg->name);
    freeType(&arg->type);
}

void freeVarDecl(VarDecl* varDecl) {
    freeIdent(&varDecl->name);
    freeType(&varDecl->type);
    freeExpr(&varDecl->expr);
}

void freeAssign(Assign* assign) {
    freeIdent(&assign->name);
    freeExpr(&assign->expr);
}

void freeReturn(Return* returnStmt) {
    freeExpr(&returnStmt->expr);
}

void freeForLoop(ForLoop* forLoopStmt) {
    freeVarDecl(&forLoopStmt->decl);
    freeExpr(&forLoopStmt->cond);
    freeAssign(&forLoopStmt->step);
    arr_free(Stmt, forLoopStmt->stmts, freeStmt);
}

void freeStmt(Stmt* stmt) {
    switch (stmt->kind) {
    case stVarDecl:
        return freeVarDecl(&stmt->varDecl);
    case stExpr:
        return freeExpr(&stmt->expr);
    case stAssign:
        return freeAssign(&stmt->assign);
    case stReturn:
        return freeReturn(&stmt->returnStmt);
    case stForLoop:
        return freeForLoop(&stmt->forLoop);
    }
}

void freeFunction(Function* function) {
    freeIdent(&function->name);
    arr_free(Arg, function->args, freeArg);
    freeType(&function->returnType);
    arr_free(Stmt, function->stmts, freeStmt);
}

void freeFile(File file) {
    arr_free(Import, file.imports.array, freeImport);
    arr_free(Constant, file.constants.array, freeConstant);
    arr_free(Struct, file.structs.array, freeStruct);
    arr_free(Uniform, file.uniforms.array, freeUniform);
    arr_free(Buffer, file.buffers.array, freeBuffer);
    arr_free(Function, file.functions.array, freeFunction);
    freeFunction(&file.main);
}
