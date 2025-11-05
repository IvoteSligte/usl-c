#include "check.h"
#include "error.h"
#include "format.h"
#include "hashmap.h"

typedef enum {
    dImport,
    dConstant,
    dStruct,
    dUniform,
    dBuffer,
    dFunction,
    dPrim, // primitive type
} DefKind;

const char* defKindString(DefKind kind) {
    switch (kind) {
    case dImport:
        return "import";
    case dConstant:
        return "constant";
    case dStruct:
        return "struct";
    case dUniform:
        return "uniform";
    case dBuffer:
        return "buffer";
    case dFunction:
        return "function";
    case dPrim:
        return "primitive";
    }
}

typedef struct {
    union {
        Import import;
        Constant constant;
        Struct struc;
        Uniform uniform;
        Buffer buffer;
        Function function;
        const char* prim;
    };
    DefKind kind;
} Def;

Def mkPrimDef(const char* name) {
    return (Def) { .kind = dPrim, .prim = name };
}

Def mkImportDef(Import import) {
    return (Def) { .kind = dImport, .import = import };
}

Def mkConstantDef(Constant constant) {
    return (Def) { .kind = dConstant, .constant = constant };
}

Def mkStructDef(Struct struc) {
    return (Def) { .kind = dStruct, .struc = struc };
}

Def mkUniformDef(Uniform uniform) {
    return (Def) { .kind = dUniform, .uniform = uniform };
}

Def mkBufferDef(Buffer buffer) {
    return (Def) { .kind = dBuffer, .buffer = buffer };
}

Def mkFunctionDef(Function function) {
    return (Def) { .kind = dFunction, .function = function };
}

HASHMAP_DECLARE_STRING(DefMap, def_map, Def);
HASHMAP_DEFINE_STRING(DefMap, def_map, Def);

// A SpanLess Type
typedef struct {
    // Non-owning string.
    // Can be NULL to represent an error.
    const char* name;
    // Array of int32_t
    // dimensions.size == 0 for a scalar
    Array dimensions;
} SLType;

const SLType ERR_SLTYPE = { .name = NULL };

SLType mkSLType(const char* name) {
    return (SLType) {
        .name = name,
        .dimensions = (Array) { .size = 0 },
    };
}

SLType typeToSLType(Type type) {
    return (SLType) {
        .name = type.name.name,
        .dimensions = type.dimensions,
    };
}

bool isErrType(SLType type) {
    return type.name == NULL;
}

bool int32ArrayEquals(Array left, Array right) {
    if (left.size != right.size) {
        return false;
    }
    for (size_t i = 0; i < left.size; i++) {
        int32_t ldim = arr_get(int32_t, left, i);
        int32_t rdim = arr_get(int32_t, right, i);
        if (ldim != rdim) {
            return false;
        }
    }
    return true;
}

bool typeEquals(SLType left, SLType right) {
    return (strcmp(left.name, right.name) == 0) && int32ArrayEquals(left.dimensions, right.dimensions);
}

bool isTypeScalar(SLType type) {
    return type.dimensions.size == 0;
}

bool isTypeArray(SLType type) {
    return type.dimensions.size > 0;
}

HASHMAP_DECLARE_STRING(LocalMap, local_map, SLType);
HASHMAP_DEFINE_STRING(LocalMap, local_map, SLType);

// Checks for an existing definition of name NAME.name and reports an error if found.
// Returns false on error.
bool checkDuplicateDefinition(Array* errors, DefMap* defMap, Ident name) {
    bool duplicate = def_map_has(defMap, name.name);
    if (duplicate) {
        Error error = mkError(
            name.span,
            "Duplicate definition: '%s' was already declared.",
            name.name);
        arr_push(errors, error);
    }
    return !duplicate;
}

void checkUndefinedType(Array* errors, const DefMap* defMap, Type type) {
    Ident name = type.name;
    Def def;
    if (!def_map_get(defMap, name.name, &def)) {
        Error error = mkError(
            name.span,
            "Unknown type: '%s' is not declared.",
            name.name);
        arr_push(errors, error);
        return;
    }
    if (def.kind != dStruct && def.kind != dPrim) {
        Error error = mkError(
            name.span,
            "Not a type: '%s' is a '%s'.",
            name.name,
            defKindString(def.kind));
        arr_push(errors, error);
    }
}

void checkStruct(Array* errors, const DefMap* defMap, const Struct struc) {
    for (size_t i = 0; i < struc.fields.size; i++) {
        Field field = arr_get(Field, struc.fields, i);
        Ident name = field.name;
        for (size_t j = 0; j < i; j++) {
            if (strcmp(arr_get(Field, struc.fields, j).name.name, name.name) == 0) {
                Error error = mkError(
                    name.span,
                    "Duplicate field: '%s' was already declared.",
                    name.name);
                arr_push(errors, error);
            }
        }
        checkUndefinedType(errors, defMap, field.type);
    }
}

bool canTypeCoerceToFloat(const char* type) {
    return strcmp(type, "B") == 0
        || strcmp(type, "I") == 0
        || strcmp(type, "U") == 0
        || strcmp(type, "N") == 0
        || strcmp(type, "F") == 0;
}

bool isTypeNumeric(const char* type) {
    return strcmp(type, "B") == 0
        || strcmp(type, "I") == 0
        || strcmp(type, "U") == 0
        || strcmp(type, "N") == 0
        || strcmp(type, "F") == 0;
}

bool isTypeSigned(const char* type) {
    return strcmp(type, "I") == 0
        || strcmp(type, "N") == 0
        || strcmp(type, "F") == 0;
}

bool canScalarTypeCoerceTo(const char* sub, const char* super) {
    // NOTE: maybe just check if type is non-primitive since those can't coerce to anything ?
    //     and then check other rules

    if (strcmp(sub, super) == 0) {
        return true;
    }
    if (strcmp(super, "F") == 0) {
        return canTypeCoerceToFloat(sub);
    }
    if (strcmp(sub, "B") == 0) {
        return isTypeNumeric(super);
    }
    return true;
}

// Returns true if one of the given types can be coerced to the other, or the types are equal.
bool canScalarTypesCoerce(const char* left, const char* right) {
    return canScalarTypeCoerceTo(left, right) || canScalarTypeCoerceTo(right, left);
}

bool canTypeCoerceTo(SLType sub, SLType super) {
    if (isTypeScalar(sub)) {
        return canScalarTypeCoerceTo(sub.name, super.name);
    }
    if (int32ArrayEquals(sub.dimensions, super.dimensions)) {
        return canScalarTypeCoerceTo(sub.name, super.name);
    }
    return false;
}

// Returns true if one of the types can be coerced to the other, or the types are equal.
bool canTypesCoerce(SLType left, SLType right) {
    if (isTypeScalar(left) || isTypeScalar(right)) {
        return canScalarTypesCoerce(left.name, right.name);
    }
    if (int32ArrayEquals(left.dimensions, right.dimensions)) {
        return canScalarTypesCoerce(left.name, right.name);
    }
    return false;
}

// Returns a string representation of this type.
char* typeString(SLType type) {
    char* s = strdup(type.name);

    for (size_t i = 0; i < type.dimensions.size; i++) {
        char* newS = strFormat("%s[%i]", s, arr_get(int32_t, type.dimensions, i));
        free(s);
        s = newS;
    }
    return s;
}

bool checkTypeEquals(Array* errors, const char* errPrefix, Span span, SLType expected, SLType found) {
    if (typeEquals(expected, found)) {
        Error error = mkError(
            span,
            "%s type mismatch: expected '%s', found '%s'.",
            errPrefix,
            typeString(expected),
            typeString(found));
        arr_push(errors, error);
        return false;
    }
    return true;
}

char* binaryOpString(BinaryOp value) {
    switch (value) {
    case opAdd:
        return "+";
    case opSub:
        return "-";
    case opMul:
        return "*";
    case opDiv:
        return "/";
    case opEq:
        return "==";
    case opNeq:
        return "!=";
    case opLeq:
        return "<=";
    case opGeq:
        return ">=";
    case opLt:
        return "<";
    case opGt:
        return ">";
    }
}

SLType checkExpr(Array* errors, const DefMap* defMap, const LocalMap* localMap, const Expr expr);

void reportInvalidOperation(Array* errors, Span span, BinaryOp op, SLType left, SLType right) {
    Error error = mkError(
        span,
        "Invalid operation: '%s' %s '%s' is not a legal operation.",
        typeString(left),
        binaryOpString(op),
        typeString(right));
    arr_push(errors, error);
}

SLType checkBinaryExpr(Array* errors, const DefMap* defMap, const LocalMap* localMap, const BinaryExpr binExpr) {
    Span span = joinSpans(binExpr.left->span, binExpr.right->span);
    SLType left = checkExpr(errors, defMap, localMap, *binExpr.left);
    SLType right = checkExpr(errors, defMap, localMap, *binExpr.right);
    bool error = isErrType(left) || isErrType(right);

    switch (binExpr.op) {
    case opEq:
    case opNeq:
        if (!error && !canTypesCoerce(left, right)) {
            reportInvalidOperation(errors, span, binExpr.op, left, right);
        }
        return mkSLType("B");
    case opAdd:
    case opSub:
    case opMul:
    case opDiv:
        if (!error && !canTypesCoerce(left, right) || !isTypeNumeric(left.name)) {
            reportInvalidOperation(errors, span, binExpr.op, left, right);
        }
        if (isErrType(left)) {
            return right;
        } else {
            return left;
        }
    case opLeq:
    case opGeq:
    case opLt:
    case opGt: {
        if (!error && !canTypesCoerce(left, right) || !isTypeNumeric(left.name)) {
            reportInvalidOperation(errors, span, binExpr.op, left, right);
        }
        return mkSLType("B");
    }
    }
}

bool checkParameterCount(Array* errors, Span span, size_t expected, size_t found) {
    if (found != expected) {
        Error error = mkError(
            span,
            "Parameter count mismatch: expected %zu parameters, found %zu",
            expected,
            found);
        arr_push(errors, error);
    }
    return found == expected;
}

const size_t NOT_FOUND = ~((size_t)0);

size_t findField(Array fields, const char* name) {
    for (size_t i = 0; i < fields.size; i++) {
        Field field = arr_get(Field, fields, i);
        if (strcmp(field.name.name, name) == 0) {
            return i;
        }
    }
    return NOT_FOUND;
}

SLType checkVar(Array* errors, const DefMap* defMap, const LocalMap* localMap, const Ident varName) {
    SLType type;
    if (local_map_get(localMap, varName.name, &type)) {
        return type;
    }
    Def def;
    if (def_map_get(defMap, varName.name, &def)) {
        switch (def.kind) {
        case dUniform:
            return typeToSLType(def.uniform.type);
        case dBuffer:
            return typeToSLType(def.buffer.type);
        case dImport:
        case dConstant:
        case dStruct:
        case dFunction:
        case dPrim: {
            Error error = mkError(
                varName.span,
                "Not a variable: '%s' is a %s, not a variable.",
                varName.name,
                defKindString(def.kind));
            arr_push(errors, error);
            return ERR_SLTYPE;
        }
        }
        __builtin_unreachable();
    }
    arr_push(errors, mkError(varName.span, "Undefined variable: '%s' is not defined.", varName.name));
    return ERR_SLTYPE;
}

SLType checkFnCall(Array* errors, const DefMap* defMap, const LocalMap* localMap, const FnCall fnCall) {
    Ident name = fnCall.name;
    Def def;
    if (def_map_get(defMap, name.name, &def)) {
        switch (def.kind) {
        case dPrim: {
            SLType type = mkSLType(def.prim);

            // TODO: check against prim signature (allow splatting? e.g. F3(xy = F2(1.0, 0.0), z = 7.0), also F3(rgb = 1.0))

            if (fnCall.params.size == 0) {
                Error error = mkError(
                    fnCall.span,
                    "Empty primitive constructor: at least one argument must be provided.");
                arr_push(errors, error);
                return type;
            }
            // NOTE: currently only scalars are supported
            Param param = arr_get(Param, fnCall.params, 0);
            SLType paramType = checkExpr(errors, defMap, localMap, *param.expr);

            if (isErrType(paramType)) {
                return type;
            }
            if (fnCall.params.size != 1 || !canTypeCoerceTo(paramType, type)) {
                Error error = mkError(
                    fnCall.span,
                    "Invalid primitive constructor: cannot construct an '%s' from these parameters.",
                    def.prim);
                arr_push(errors, error);
            }
            return type;
        }
        case dStruct: {
            SLType returnType = typeToSLType(def.function.returnType);
            size_t argCount = def.struc.fields.size;
            if (!checkParameterCount(errors, fnCall.span, argCount, fnCall.params.size)) {
                return returnType;
            }
            bool usedFields[argCount];
            for (size_t i = 0; i < argCount; i++) {
                usedFields[i] = false;
            }
            for (size_t i = 0; i < argCount; i++) {
                Param param = arr_get(Param, fnCall.params, i);
                SLType type = checkExpr(errors, defMap, localMap, *param.expr);
                if (isErrType(type)) {
                    continue;
                }
                if (!param.named) {
                    Error error = mkError(
                        param.expr->span,
                        "Unnamed struct parameter: positional struct parameters are currently unsupported.");
                    arr_push(errors, error);
                    break;
                }
                size_t argIndex = findField(def.struc.fields, param.name.name);

                if (argIndex == NOT_FOUND) {
                    Error error = mkError(
                        param.span,
                        "Unknown named parameter: '%s' does not exist.", param.name.name);
                    arr_push(errors, error);
                    continue;
                }
                if (usedFields[argIndex]) {
                    Error error = mkError(
                        param.span,
                        "Duplicate named parameter: '%s' already used.", param.name.name);
                    arr_push(errors, error);
                    // fallthrough, still type check
                }
                usedFields[argIndex] = true;

                Arg arg = arr_get(Arg, def.function.args, argIndex);
                SLType argType = typeToSLType(arg.type);
                checkTypeEquals(errors, "Field", param.expr->span, type, argType);
            }
            return returnType;
        }
        case dFunction: {
            SLType returnType = typeToSLType(def.function.returnType);
            if (!checkParameterCount(errors, fnCall.span, def.function.args.size, fnCall.params.size)) {
                return returnType;
            }
            for (size_t i = 0; i < def.function.args.size; i++) {
                Param param = arr_get(Param, fnCall.params, i);
                SLType type = checkExpr(errors, defMap, localMap, *param.expr);
                if (isErrType(type)) {
                    continue;
                }
                if (param.named) {
                    Error error = mkError(
                        param.span,
                        "Named function parameter: named function parameters are currently unsupported.");
                    arr_push(errors, error);
                    break;
                }
                Arg arg = arr_get(Arg, def.function.args, i);
                SLType argType = typeToSLType(arg.type);
                checkTypeEquals(errors, "Parameter", param.expr->span, argType, type);
            }
            return returnType;
        }
        case dUniform:
        case dBuffer:
        case dImport:
        case dConstant:
            arr_push(errors, mkError(name.span, "Not a variable: '%s' is a '%s', not a variable.", name.name, defKindString(def.kind)));
            return ERR_SLTYPE;
        }
        __builtin_unreachable();
    }
    SLType type;
    if (local_map_get(localMap, name.name, &type)) {
        arr_push(errors, mkError(name.span, "Not a function: '%s' is a local variable, not a function.", name.name, defKindString(def.kind)));
        return ERR_SLTYPE;
    }
    arr_push(errors, mkError(name.span, "Undefined function: '%s' is not defined.", name.name));
    return ERR_SLTYPE;
}

SLType checkMember(Array* errors, const DefMap* defMap, const LocalMap* localMap, const MemberExpr member) {
    SLType type = checkExpr(errors, defMap, localMap, *member.expr);

    if (isErrType(type)) {
        return ERR_SLTYPE;
    }
    if (isTypeArray(type)) {
        // TODO: array of primitive types allows .xyzw .rgb .uv (splat) access

        Error error = mkError(
            member.span,
            "Array member access: array type '%s' does not have member '%s'.",
            typeString(type),
            member.member.name);
        arr_push(errors, error);
        return mkSLType(type.name); // return element type
    }
    // NOTE: since type is not an array, we can use type.name directly
    Def def;
    // would have already gotten a type error in the checkExpr otherwise
    assert(def_map_get(defMap, type.name, &def));

    if (def.kind != dStruct) {
        Span span = member.expr->span;
        arr_push(errors, mkError(span, "Not a struct: '%s' is a %s not a struct.", type.name, defKindString(def.kind)));
        return ERR_SLTYPE;
    }
    for (size_t i = 0; i < def.struc.fields.size; i++) {
        Field field = arr_get(Field, def.struc.fields, i);
        if (strcmp(field.name.name, member.member.name) == 0) {
            return typeToSLType(field.type);
        }
    }
    // field not found
    Span span = member.expr->span;
    arr_push(errors, mkError(span, "Undefined field: '%s' is not a field of struct '%s'.", member.member.name, type.name));
    return ERR_SLTYPE;
}

SLType checkNegate(Array* errors, const DefMap* defMap, const LocalMap* localMap, const Negate negate) {
    SLType type = checkExpr(errors, defMap, localMap, *negate.expr);
    if (isErrType(type)) {
        return ERR_SLTYPE;
    }
    if (!isTypeSigned(type.name)) {
        Span span = negate.expr->span;
        arr_push(errors, mkError(span, "Invalid negation: -'%s' is invalid.", typeString(type)));
    }
    return type;
}

SLType checkExpr(Array* errors, const DefMap* defMap, const LocalMap* localMap, const Expr expr) {
    switch (expr.kind) {
    case exInt:
        return mkSLType("I");
    case exFloat:
        return mkSLType("F");
    case exVar:
        return checkVar(errors, defMap, localMap, expr.varName);
    case exFnCall:
        return checkFnCall(errors, defMap, localMap, expr.fnCall);
    case exBinary:
        return checkBinaryExpr(errors, defMap, localMap, expr.binary);
    case exMember:
        return checkMember(errors, defMap, localMap, expr.member);
    case exNegate:
        return checkNegate(errors, defMap, localMap, expr.negate);
    }
}

void checkVarDecl(Array* errors, const DefMap* defMap, LocalMap* localMap, const VarDecl varDecl) {
    checkUndefinedType(errors, defMap, varDecl.type);

    if (local_map_has(localMap, varDecl.name.name)) {
        Error error = mkError(
            varDecl.span,
            "Local redefinition: variable '%s' is already defined.",
            varDecl.name.name);
        arr_push(errors, error);
        return;
    }
    // TODO: what if the type is not defined? still insert?
    //     (also applicable for function params n struct fields)
    local_map_insert(localMap, varDecl.name.name, typeToSLType(varDecl.type));
}

void checkAssign(Array* errors, const DefMap* defMap, LocalMap* localMap, const Assign assign) {
    SLType type = checkExpr(errors, defMap, localMap, assign.expr);
    if (isErrType(type)) {
        return;
    }
    SLType exprType;
    if (!local_map_get(localMap, assign.name.name, &exprType)) {
        Error error = mkError(
            assign.span, // FIXME: invalid span
            "Undefined variable: variable '%s' is not defined.",
            assign.name.name);
        arr_push(errors, error);
        return;
    }
    checkTypeEquals(errors, "Assignment", assign.span, type, exprType);
}

void checkReturn(Array* errors, const DefMap* defMap, const LocalMap* localMap, const SLType returnType, const Return returnStmt) {
    SLType type = checkExpr(errors, defMap, localMap, returnStmt.expr);
    if (isErrType(type)) {
        return;
    }
    checkTypeEquals(errors, "Return", returnStmt.expr.span, returnType, type);
}

void checkStmt(Array* errors, const DefMap* defMap, LocalMap* localMap, const SLType returnType, const Stmt stmt) {
    switch (stmt.kind) {
    case stExpr:
        checkExpr(errors, defMap, localMap, stmt.expr);
        return;
    case stVarDecl:
        return checkVarDecl(errors, defMap, localMap, stmt.varDecl);
    case stAssign:
        return checkAssign(errors, defMap, localMap, stmt.assign);
    case stReturn: {
        return checkReturn(errors, defMap, localMap, returnType, stmt.returnStmt);
    }
    }
}

void checkFunction(Array* errors, const DefMap* defMap, const Function function) {
    LocalMap localMap = { 0 };

    for (size_t i = 0; i < function.args.size; i++) {
        Arg arg = arr_get(Arg, function.args, i);
        checkUndefinedType(errors, defMap, arg.type);

        if (local_map_has(&localMap, arg.name.name)) {
            Error error = mkError(
                arg.span,
                "Duplicate argument: '%s' was already declared.",
                arg.name.name);
            arr_push(errors, error);
            continue;
        }
        local_map_insert(&localMap, arg.name.name, typeToSLType(arg.type));
    }
    checkUndefinedType(errors, defMap, function.returnType);
    // NOTE: return if there are arg / returnType errors?

    for (size_t i = 0; i < function.stmts.size; i++) {
        Stmt stmt = arr_get(Stmt, function.stmts, i);
        checkStmt(errors, defMap, &localMap, typeToSLType(function.returnType), stmt);
        // TODO: check stmt return type (if .exists) against desired return type
        //     since returns can happen in IF, WHILE, FOR as well, maybe returnType should be passed to checkStmt?
    }
    // TODO: check if function always returns (= last stmt always returns?)
    // TODO: check for dead code after statement that always returns (checkStmt -> bool ?)
}

// NOTE: maybe arrays should have a virtual .size field?
// NOTE: idea: for i in 0 to 10

// NOTE: buffers in GLSL always need a block { fields }, but they don't in US

// TODO: check that constant.expr is evaluatable at compile-time

// Returns an array of Errors.
Array check(File file) {
    Array errors = (Array) {};
    DefMap defMap = { 0 };

    def_map_insert(&defMap, "", mkPrimDef("")); // absence of type
    def_map_insert(&defMap, "main", mkFunctionDef(file.main));

    // TODO: F2, F3, F4, I2, I3, I4, U2, U3, U4, B2, B3, B4, N2, N3, N4, M2, M3, M4, M2x3, M3x2, M4x2, M4x3, M2x4, M3x4

    def_map_insert(&defMap, "F", mkPrimDef("F")); // float
    def_map_insert(&defMap, "I", mkPrimDef("I")); // int
    def_map_insert(&defMap, "U", mkPrimDef("U")); // uint
    def_map_insert(&defMap, "B", mkPrimDef("B")); // bool
    def_map_insert(&defMap, "N", mkPrimDef("N")); // normalized float

    Array imports = file.imports.array;
    Array constants = file.constants.array;
    Array structs = file.structs.array;
    Array uniforms = file.uniforms.array;
    Array buffers = file.buffers.array;
    Array functions = file.functions.array;

    if (imports.size > 0) {
        Import import = arr_get(Import, imports, 0);
        Array* errs = &errors;
        arr_push(errs, mkWarn(import.name.span, "Imports are not yet supported."));
    }
    for (size_t i = 0; i < constants.size; i++) {
        Constant con = arr_get(Constant, constants, i);
        if (checkDuplicateDefinition(&errors, &defMap, con.name)) {
            def_map_insert(&defMap, con.name.name, mkConstantDef(con));
        }
        checkUndefinedType(&errors, &defMap, con.type);
    }
    for (size_t i = 0; i < structs.size; i++) {
        Struct struc = arr_get(Struct, structs, i);
        if (checkDuplicateDefinition(&errors, &defMap, struc.name)) {
            def_map_insert(&defMap, struc.name.name, mkStructDef(struc));
        }
        checkStruct(&errors, &defMap, struc);
    }
    for (size_t i = 0; i < uniforms.size; i++) {
        Uniform uniform = arr_get(Uniform, uniforms, i);
        if (checkDuplicateDefinition(&errors, &defMap, uniform.name)) {
            def_map_insert(&defMap, uniform.name.name, mkUniformDef(uniform));
        }
        checkUndefinedType(&errors, &defMap, uniform.type);
    }
    for (size_t i = 0; i < buffers.size; i++) {
        Buffer buffer = arr_get(Buffer, buffers, i);
        if (checkDuplicateDefinition(&errors, &defMap, buffer.name)) {
            def_map_insert(&defMap, buffer.name.name, mkBufferDef(buffer));
        }
        checkUndefinedType(&errors, &defMap, buffer.type);
    }
    for (size_t i = 0; i < functions.size; i++) {
        Function function = arr_get(Function, functions, i);
        if (checkDuplicateDefinition(&errors, &defMap, function.name)) {
            def_map_insert(&defMap, function.name.name, mkFunctionDef(function));
        }
        checkFunction(&errors, &defMap, function);
    }
    checkFunction(&errors, &defMap, file.main);

end:
    def_map_free(&defMap);
    return errors;
}
