#include "../array.h"
#include "glsl/ast.h"
#include <stdlib.h>

void freeGLExpr(GLExpr node);
void freeGLStmt(GLStmt node);

void freeGLType(GLType node) {
    free(node.name);
}

void freeGLTypedVar(GLTypedVar node) {
    free(node.name);
    freeGLType(node.type);
}

void freeGLProp(GLProp node) {
    free(node.name);
    freeGLExpr(*node.expr);
}

void freeGLFnCall(GLFnCall node) {
    free(node.name);
    arr_free(GLParam, node.params, freeGLExpr);
}

void freeGLBinaryExpr(GLBinaryExpr node) {
    freeGLExpr(*node.left);
    freeGLExpr(*node.right);
    free(node.left); // dealloc box
    free(node.right); // dealloc box
}

void freeGLMemberExpr(GLMemberExpr node) {
    freeGLExpr(*node.expr);
    free(node.member);
    free(node.expr); // dealloc box
}

void freeGLIndexExpr(GLIndexExpr node) {
    freeGLExpr(*node.expr);
    freeGLExpr(*node.index);
    free(node.expr); // dealloc box
    free(node.index); // dealloc box
}

void freeGLUnaryExpr(GLUnaryExpr node) {
    freeGLExpr(*node.expr);
    free(node.expr); // dealloc box
}

void freeGLExpr(GLExpr node) {
    switch (node.kind) {
    case glexNothing:
        return;
    case glexInt:
        return;
    case glexFloat:
        return;
    case glexBool:
        return;
    case glexVar:
        free(node.var);
        return;
    case glexFnCall:
        freeGLFnCall(node.fnCall);
        return;
    case glexBinary:
        freeGLBinaryExpr(node.binary);
        return;
    case glexMember:
        freeGLMemberExpr(node.member);
        return;
    case glexIndex:
        freeGLIndexExpr(node.index);
        return;
    case glexUnary:
        freeGLUnaryExpr(node.unary);
        return;
    }
}

void freeGLVarDecl(GLVarDecl node) {
    freeGLTypedVar(node.var);
    freeGLExpr(node.expr);
}

void freeGLAssign(GLAssign node) {
    freeGLExpr(node.target);
    freeGLExpr(node.expr);
}

void freeGLIfStmt(GLIfStmt node) {
    freeGLExpr(node.cond);
    arr_free(GLStmt, node.stmts, freeGLStmt);
}

void freeGLForLoop(GLForLoop node) {
    freeGLVarDecl(node.decl);
    freeGLExpr(node.cond);
    freeGLAssign(node.step);
    arr_free(GLStmt, node.stmts, freeGLStmt);
}

void freeGLStmt(GLStmt node) {
    switch (node.kind) {
    case glstVarDecl:
        return freeGLVarDecl(node.varDecl);
    case glstExpr:
        return freeGLExpr(node.expr);
    case glstAssign:
        return freeGLAssign(node.assign);
    case glstReturn:
        return freeGLExpr(node.returnStmt);
    case glstIfStmt:
        return freeGLIfStmt(node.ifStmt);
    case glstForLoop:
        return freeGLForLoop(node.forLoop);
    }
}

void freeGLStruct(GLStruct node) {
    free(node.name);
    arr_free(GLField, node.fields, freeGLTypedVar);
}

void freeGLFunction(GLFunction node) {
    free(node.name);
    arr_free(GLArg, node.args, freeGLTypedVar);
    freeGLType(node.returnType);
    arr_free(GLStmt, node.stmts, freeGLStmt);
}

void freeGLFile(GLFile node) {
    arr_free(GLConstant, node.constants, freeGLVarDecl);
    arr_free(GLStruct, node.structs, freeGLStruct);
    arr_free(GLBuffer, node.buffers, freeGLTypedVar);
    arr_free(GLFunction, node.functions, freeGLFunction);
}

void glslFreeFile(GLFile file) {
    freeGLFile(file);
}
