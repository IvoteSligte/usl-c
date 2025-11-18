#include "ast.h"
#include "free_ast.h"

void freeIdent(Ident* ident) {
    free(ident->name);
}

void freeType(Type* type) {
    freeIdent(&type->name);
    free(type->dimensions.data);
}

void freeTypedVar(TypedVar* var) {
    freeIdent(&var->name);
    freeType(&var->type);
}

void freeParam(Param* param) {
    freeExpr(param->expr);
    free(param->expr); // dealloc box
}

void freeFnCall(FnCall* fnCall) {
    freeIdent(&fnCall->name);
    arr_free(Param, fnCall->params, freeParam);
}

void freeProp(Prop* prop) {
    freeIdent(&prop->name);
    freeExpr(prop->expr);
    free(prop->expr); // dealloc box
}

void freeConstruct(Construct* construct) {
    freeIdent(&construct->name);
    arr_free(Prop, construct->props, freeProp);
}

void freeBinaryExpr(BinaryExpr* binary) {
    freeExpr(binary->left);
    freeExpr(binary->right);
    free(binary->left); // dealloc box
    free(binary->right); // dealloc box
}

void freeMemberExpr(MemberExpr* member) {
    freeExpr(member->expr);
    freeIdent(&member->member);
    free(member->expr); // dealloc box
}

void freeIndexExpr(IndexExpr* index) {
    freeExpr(index->expr);
    freeExpr(index->index);
    free(index->expr); // dealloc box
    free(index->index); // dealloc box
}

void freeRepeat(Repeat* repeat) {
    freeExpr(repeat->expr);
    free(repeat->expr); // dealloc box
}

void freeUnaryExpr(UnaryExpr* unary) {
    freeExpr(unary->expr);
    free(unary->expr); // dealloc box
}

void freeExpr(Expr* expr) {
    switch (expr->kind) {
    case exNothing:
    case exInt:
    case exFloat:
    case exBool:
        break;
    case exVar:
        freeIdent(&expr->var);
        break;
    case exFnCall:
        freeFnCall(&expr->fnCall);
        break;
    case exConstruct:
        freeConstruct(&expr->construct);
        break;
    case exBinary:
        freeBinaryExpr(&expr->binary);
        break;
    case exMember:
        freeMemberExpr(&expr->member);
        break;
    case exIndex:
        freeIndexExpr(&expr->index);
        break;
    case exRepeat:
        freeRepeat(&expr->repeat);
        break;
    case exUnary:
        freeUnaryExpr(&expr->unary);
        break;
    default:
        // checks for reachability with -fsanitize=undefined
        __builtin_unreachable();
    }
    free(expr->type.dimensions.data);
}

void freeImport(Import* import) {
    freeIdent(&import->name);
}

void freeConstant(Constant* constant) {
    freeTypedVar(&constant->var);
    freeExpr(&constant->expr);
}

void freeBuffer(Buffer* buffer) {
    freeTypedVar(&buffer->var);
}

void freeField(Field* field) {
    freeTypedVar(field);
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
    freeTypedVar(&varDecl->var);
    freeExpr(&varDecl->expr);
}

void freeAssign(Assign* assign) {
    freeExpr(&assign->target);
    freeExpr(&assign->expr);
}

void freeReturn(Return* returnStmt) {
    freeExpr(&returnStmt->expr);
}

void freeIfStmt(IfStmt* ifStmtStmt) {
    freeExpr(&ifStmtStmt->cond);
    arr_free(Stmt, ifStmtStmt->stmts, freeStmt);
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
    case stIfStmt:
        return freeIfStmt(&stmt->ifStmt);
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
    arr_free(Buffer, file.buffers.array, freeBuffer);
    arr_free(Function, file.functions.array, freeFunction);
    freeFunction(&file.main);
}
