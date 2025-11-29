#include "../alloc.h"
#include "../ast.h"
#include "../format.h"
#include "glsl/ast.h"
#include "prim.h"
#include <assert.h>

GLExpr mkGLInt(int32_t n) {
    return (GLExpr) {
        .intLit = n,
        .kind = glexInt
    };
}

GLExpr mkGLVar(char* name) {
    return (GLExpr) {
        .var = name,
        .kind = glexVar
    };
}

GLVarDecl mkGLVarDecl(char* name, GLExpr expr, char* typeName, int32_t typeDimension) {
    return (GLVarDecl) {
        .var = (GLTypedVar) {
            .name = name,
            .type = (GLType) { .name = typeName, .dimension = typeDimension },
        },
        .expr = expr,
    };
}

GLStmt mkGLVarDeclStmt(char* name, GLExpr expr, char* typeName, int32_t typeDimension) {
    return (GLStmt) {
        .varDecl = mkGLVarDecl(name, expr, typeName, typeDimension),
        .kind = glstVarDecl,
    };
}

GLExpr mkGLIndexExpr(GLExpr expr, GLExpr index) {
    return (GLExpr) {
        .index = (GLIndexExpr) {
            .expr = alloc(expr),
            .index = alloc(index),
        },
        .kind = glexIndex
    };
}

GLExpr mkGLBinaryExpr(GLBinaryOp op, GLExpr left, GLExpr right) {
    return (GLExpr) {
        .binary = (GLBinaryExpr) {
            .left = alloc(left),
            .right = alloc(right),
        },
        .kind = glexBinary
    };
}

char* toGLIdent(const Ident* node) {
    return strdup(node->name);
}

static int32_t flattenDimensions(const Array dimensions) {
    int32_t dim = 1;
    arr_iter(int32_t, dimensions, i, d, dim *= *d);
    return dim;
}

char* toGLTypeName(const char* name) {
    if (strcmp(name, PRIM_NO_TYPE.name) == 0) {
        return strdup("void");
    }
    if (strcmp(name, PRIM_NORM.name) == 0
        || strcmp(name, PRIM_FLOAT.name) == 0) {
        return strdup("float");
    }
    if (strcmp(name, PRIM_BOOL.name) == 0) {
        return strdup("bool");
    }
    if (strcmp(name, PRIM_UINT.name) == 0) {
        return strdup("uint");
    }
    if (strcmp(name, PRIM_INT.name) == 0) {
        return strdup("int");
    }
    return strdup(name);
}

GLType toGLType(const Type* node) {
    int dimension = flattenDimensions(node->dimensions);
    char* name = toGLTypeName(node->name.name);

    // TODO: take into account mapping to vec* and mat*
    return (GLType) { .name = name, .dimension = dimension };
}

GLTypedVar toGLTypedVar(const TypedVar* node) {
    return (GLTypedVar) {
        .name = toGLIdent(&node->name),
        .type = toGLType(&node->type)
    };
}

GLParam toGLParam(Array* stmts, const Param* node);

GLExpr toGLFnCall(Array* stmts, const FnCall* node, const ExprType* exprType) {
    GLExpr glFnCall = (GLExpr) {
        .fnCall = (GLFnCall) {
            .name = toGLIdent(&node->name),
            .params = arr_map(const Param, node->params, i, param, toGLParam(stmts, param)),
        },
        .kind = glexFnCall,
    };

    // TODO: take into account mapping to vec* and mat*
    if (exprType->dimensions.size > 0) {
        return (GLExpr) {
            .member = (GLMemberExpr) {
                .expr = alloc(glFnCall),
                .member = strdup("o") },
            .kind = glexMember,
        };
    }
    return glFnCall;
}

GLExpr toGLExpr(Array* stmts, const Expr* node);

GLParam toGLParam(Array* stmts, const Param* node) {
    return toGLExpr(stmts, node->expr);
}

GLFnCall toGLConstruct(Array* stmts, const Construct* node) {
    return (GLFnCall) {
        .name = toGLIdent(&node->name),
        // FIXME: properly order properties since they are position-dependent in GLSL
        .params = arr_map(const Prop, node->props, i, prop, toGLExpr(stmts, prop->expr))
    };
}

GLBinaryOp toGLBinaryOp(BinaryOp op) {
    switch (op) {
    case opAdd:
        return glopAdd;
    case opSub:
        return glopSub;
    case opMul:
        return glopMul;
    case opDiv:
        return glopDiv;
    case opEq:
        return glopEq;
    case opNeq:
        return glopNeq;
    case opLeq:
        return glopLeq;
    case opGeq:
        return glopGeq;
    case opLt:
        return glopLt;
    case opGt:
        return glopGt;
    case opAnd:
        return glopAnd;
    case opOr:
        return glopOr;
    case opBitAnd:
        return glopBitAnd;
    case opBitOr:
        return glopBitOr;
    case opXor:
        return glopXor;
    case opShl:
        return glopShl;
    case opShr:
        return glopShr;
    }
}

GLBinaryExpr toGLBinaryExpr(Array* stmts, const BinaryExpr* node) {
    // TODO: desugar array operations
    return (GLBinaryExpr) {
        .op = toGLBinaryOp(node->op),
        .left = alloc(toGLExpr(stmts, node->left)),
        .right = alloc(toGLExpr(stmts, node->right))
    };
}

GLMemberExpr toGLMemberExpr(Array* stmts, const MemberExpr* node) {
    return (GLMemberExpr) {
        .expr = alloc(toGLExpr(stmts, node->expr)),
        .member = toGLIdent(&node->member),
    };
}

GLIndexExpr toGLIndexExpr(Array* stmts, const IndexExpr* node) {
    // array [N][M];
    // array[n][m] -> array[N * n + m]
    if (node->expr->kind == exIndex) {
        IndexExpr* subExpr = &node->expr->index;
        GLExpr array = toGLExpr(stmts, subExpr->expr);
        int32_t N = *arr_first(int32_t, subExpr->expr->type.dimensions);
        GLExpr n = toGLExpr(stmts, subExpr->index);
        GLExpr m = toGLExpr(stmts, node->index);

        return (GLIndexExpr) {
            .expr = alloc(array),
            .index = alloc(mkGLBinaryExpr(glopAdd, mkGLBinaryExpr(glopMul, mkGLInt(N), n), m))
        };
    }
    return (GLIndexExpr) {
        .expr = alloc(toGLExpr(stmts, node->expr)),
        .index = alloc(toGLExpr(stmts, node->index)),
    };
}

static const GLExpr GLEXPR_NOTHING = (GLExpr) { .kind = glexNothing };

GLExpr toGLRepeat(Array* stmts, const Repeat* node) {
    // TODO: also have this work for N # [M]F that flattens to [N * M]F
    char* valueName = strFormat("in%zu_", stmts->size);
    int32_t valueDim = flattenDimensions(node->expr->type.dimensions);
    char* outputName = strFormat("out%zu_", stmts->size);
    char* iter = "i_";
    char* typeName = toGLTypeName(node->expr->type.name);

    GLStmt valueVarDecl = mkGLVarDeclStmt(valueName, toGLExpr(stmts, node->expr), typeName, valueDim);
    GLStmt outputVarDecl = mkGLVarDeclStmt(outputName, GLEXPR_NOTHING, strdup(typeName), valueDim * node->count);
    GLStmt forLoop = (GLStmt) {
        .forLoop = (GLForLoop) {
            .decl = mkGLVarDecl(strdup(iter), mkGLInt(0), strdup("int"), 0),
            .cond = (GLExpr) {
                .binary = (GLBinaryExpr) {
                    .op = glopLt,
                    .left = alloc(mkGLVar(strdup(iter))),
                    .right = alloc(mkGLInt(node->count)),
                },
                .kind = glexBinary,
            },
            .step = (GLAssign) {
                .op = glassAdd,
                .target = mkGLVar(strdup(iter)),
                .expr = mkGLInt(1),
            },
            .stmts = arr_one(((GLStmt) {
                .assign = (GLAssign) {
                    .op = glassNormal,
                    .target = mkGLIndexExpr(mkGLVar(strdup(outputName)), mkGLVar(strdup(iter))),
                    .expr = mkGLIndexExpr(mkGLVar(strdup(valueName)), mkGLVar(strdup(iter))),
                },
                .kind = glstAssign,
            })) },
        .kind = glstForLoop
    };
    arr_push(stmts, valueVarDecl);
    arr_push(stmts, outputVarDecl);
    arr_push(stmts, forLoop);
    return mkGLVar(strdup(outputName));
}

GLUnaryOp toGLUnaryOp(UnaryOp op) {
    switch (op) {
    case opNeg:
        return glopNeg;
    case opNot:
        return glopNot;
    case opFlip:
        return glopFlip;
    }
}

GLUnaryExpr toGLUnaryExpr(Array* stmts, const UnaryExpr* node) {
    return (GLUnaryExpr) {
        .op = toGLUnaryOp(node->op),
        .expr = alloc(toGLExpr(stmts, node->expr))
    };
}

GLExpr toGLExpr(Array* stmts, const Expr* node) {
    switch (node->kind) {
    case exNothing:
        return GLEXPR_NOTHING;
    case exInt:
        return (GLExpr) { .intLit = node->intLit, .kind = glexInt };
    case exFloat:
        return (GLExpr) { .floatLit = node->floatLit, .kind = glexFloat };
    case exBool:
        return (GLExpr) { .boolLit = node->boolLit, .kind = glexBool };
    case exVar:
        return (GLExpr) { .var = toGLIdent(&node->var), .kind = glexVar };
    case exFnCall:
        return toGLFnCall(stmts, &node->fnCall, &node->type);
    case exConstruct:
        return (GLExpr) { .fnCall = toGLConstruct(stmts, &node->construct), .kind = glexFnCall };
    case exBinary:
        return (GLExpr) { .binary = toGLBinaryExpr(stmts, &node->binary), .kind = glexBinary };
    case exMember:
        return (GLExpr) { .member = toGLMemberExpr(stmts, &node->member), .kind = glexMember };
    case exIndex:
        return (GLExpr) { .index = toGLIndexExpr(stmts, &node->index), .kind = glexIndex };
    case exRepeat:
        return toGLRepeat(stmts, &node->repeat);
    case exUnary:
        return (GLExpr) { .unary = toGLUnaryExpr(stmts, &node->unary), .kind = glexUnary };
    default:
        __builtin_unreachable();
    }
}

GLStmt toGLStmt(Array* stmts, const Stmt* node);

Array toGLStmts(const Array stmts) {
    Array glStmts = arr_empty;
    arr_iter(Stmt, stmts, i, stmt, {
        GLStmt glStmt = toGLStmt(&glStmts, stmt);
        arr_push(&glStmts, glStmt);
    });
    return glStmts;
}

GLVarDecl toGLVarDecl(Array* stmts, const VarDecl* node) {
    return (GLVarDecl) {
        .var = toGLTypedVar(&node->var),
        .expr = toGLExpr(stmts, &node->expr)
    };
}

GLAssignOp toGLAssignOp(AssignOp op) {
    switch (op) {
    case assNormal:
        return glassNormal;
    case assAdd:
        return glassAdd;
    case assSub:
        return glassSub;
    case assMul:
        return glassMul;
    case assDiv:
        return glassDiv;
    }
}

GLAssign toGLAssign(Array* stmts, const Assign* node) {
    return (GLAssign) {
        .op = toGLAssignOp(node->op),
        // FIXME: if node->target is a doubly nested array, then this does not work
        // NOTE: maybe generating loop-element-copy functions is better than creating a bunch of for-loops inline
        //     ... although it might make the GLSL->machine code generation slower on some hardware
        .target = toGLExpr(stmts, &node->target),
        .expr = toGLExpr(stmts, &node->expr)
    };
}

GLReturn toGLReturn(Array* stmts, const Return* node) {
    return toGLExpr(stmts, &node->expr);
}

GLIfStmt toGLIfStmt(Array* stmts, const IfStmt* node) {
    return (GLIfStmt) {
        .cond = toGLExpr(stmts, &node->cond),
        .stmts = toGLStmts(node->stmts)
    };
}

// FIXME: array (binary) operations in for-loop header requires rewriting the for-loop to a while-loop
//     specifically, in .decl it requires moving the decl to before the loop
//     in .cond it requires using a while(true) loop with an if-statement that breaks on condition fail
//         in the loop body
//     and in .step the loop needs to also become a while-loop
// NOTE: functions can solve this
GLForLoop toGLForLoop(Array* stmts, const ForLoop* node) {
    return (GLForLoop) {
        .decl = toGLVarDecl(stmts, &node->decl),
        .cond = toGLExpr(stmts, &node->cond),
        .step = toGLAssign(stmts, &node->step),
        .stmts = toGLStmts(node->stmts),
    };
}

GLStmt toGLStmt(Array* stmts, const Stmt* node) {
    switch (node->kind) {
    case stVarDecl:
        return (GLStmt) { .varDecl = toGLVarDecl(stmts, &node->varDecl), .kind = glstVarDecl };
    case stExpr:
        return (GLStmt) { .expr = toGLExpr(stmts, &node->expr), .kind = glstExpr };
    case stAssign:
        return (GLStmt) { .assign = toGLAssign(stmts, &node->assign), .kind = glstAssign };
    case stReturn:
        return (GLStmt) { .returnStmt = toGLReturn(stmts, &node->returnStmt), .kind = glstReturn };
    case stIfStmt:
        return (GLStmt) { .ifStmt = toGLIfStmt(stmts, &node->ifStmt), .kind = glstIfStmt };
    case stForLoop:
        return (GLStmt) { .forLoop = toGLForLoop(stmts, &node->forLoop), .kind = glstForLoop };
    default:
        __builtin_unreachable();
    }
}

GLConstant toGLConstant(const Constant* node) {
    Array stmts = arr_empty;
    GLExpr expr = toGLExpr(&stmts, &node->expr);
    // TODO: map to constant literal array
    assert(stmts.size == 0);

    return (GLConstant) {
        .var = toGLTypedVar(&node->var),
        .expr = expr
    };
}

GLBuffer toGLBuffer(const Buffer* node) {
    return toGLTypedVar(&node->var);
}

GLStruct toGLStruct(const Struct* node) {
    return (GLStruct) {
        .name = toGLIdent(&node->name),
        .fields = arr_map(Field, node->fields, i, field, toGLTypedVar(field))
    };
}

GLType toGLReturnType(Array* structs, const char* functionName, const Type* node) {
    GLType type = toGLType(node);
    if (type.dimension <= 1) {
        return type;
    }
    char* returnTypeName = strFormat("%s_return_", functionName);
    GLStruct returnStruc = (GLStruct) {
        .name = strdup(returnTypeName),
        .fields = arr_one(((GLField) {
            .name = strdup("o"),
            .type = type,
        })),
    };
    arr_push(structs, returnStruc);

    return (GLType) {
        .name = returnTypeName,
        .dimension = 0
    };
}

GLFunction toGLFunction(Array* structs, const Function* node) {
    return (GLFunction) {
        .name = toGLIdent(&node->name),
        .args = arr_map(Arg, node->args, i, arg, toGLTypedVar(arg)),
        .returnType = toGLReturnType(structs, node->name.name, &node->returnType),
        .stmts = toGLStmts(node->stmts),
    };
}

GLFile toGLFile(const File* node) {
    // TODO: imports

    Array structs = arr_map(Struct, node->structs.array, i, struc, toGLStruct(struc));

    Array functions = arr_map(Function, node->functions.array, i, function, toGLFunction(&structs, function));
    arr_push(&functions, toGLFunction(&structs, &node->main));

    return (GLFile) {
        .constants = arr_map(Constant, node->constants.array, i, constant, toGLConstant(constant)),
        .structs = structs,
        .buffers = arr_map(Buffer, node->buffers.array, i, buffer, toGLBuffer(buffer)),
        .functions = functions,
    };
}

GLFile glslTranslateFile(const File* file) {
    return toGLFile(file);
}
