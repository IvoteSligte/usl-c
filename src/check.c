#include "check.h"
#include "error.h"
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

const Span NO_SPAN = {
    .firstLine = 0,
    .firstColumn = 0,
    .lastLine = 0,
    .lastColumn = 0,
};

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

void checkDuplicateFields(Array* errors, const Array fields) {
    for (size_t i = 0; i < fields.size; i++) {
        Field field = arr_get(Field, fields, i);
        Ident name = field.name;
        for (size_t j = 0; j < i; j++) {
            if (strcmp(arr_get(Field, fields, j).name.name, name.name) == 0) {
                Error error = mkError(
                    name.span,
                    "Duplicate field: '%s' was already declared.",
                    name.name);
                arr_push(errors, error);
            }
        }
    }
}

void checkDuplicateArgs(Array* errors, const Array args) {
    for (size_t i = 0; i < args.size; i++) {
        Arg arg = arr_get(Arg, args, i);
        Ident name = arg.name;
        for (size_t j = 0; j < i; j++) {
            if (strcmp(arr_get(Arg, args, j).name.name, name.name) == 0) {
                Error error = mkError(
                    name.span,
                    "Duplicate argument: '%s' was already declared.",
                    name.name);
                arr_push(errors, error);
            }
        }
    }
}

void checkUndefinedFieldTypes(Array* errors, const DefMap* defMap, const Array fields) {
    for (size_t i = 0; i < fields.size; i++) {
        Field field = arr_get(Field, fields, i);
        checkUndefinedType(errors, defMap, field.type);
    }
}

void checkUndefinedArgTypes(Array* errors, const DefMap* defMap, const Array args) {
    for (size_t i = 0; i < args.size; i++) {
        Arg arg = arr_get(Arg, args, i);
        checkUndefinedType(errors, defMap, arg.type);
    }
}

Span joinSpans(Span left, Span right) {
    return (Span) {
        .firstLine = left.firstLine,
        .firstColumn = left.firstColumn,
        .lastLine = right.lastLine,
        .lastColumn = right.lastColumn,
    };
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

Span getExprSpan(const Expr expr) {
    switch (expr.kind) {
    case exInt:
    case exFloat:
    case exVar:
    case exFnCall:
    case exBinary:
    case exMember:
    case exNegate:
        return NO_SPAN; // TODO:
    }
}

SLType checkExpr(Array* errors, const DefMap* defMap, const LocalMap* localMap, const Expr expr);

void reportInvalidOperation(Array* errors, Span span, BinaryOp op, SLType left, SLType right) {
    Error error = mkError(
        span,
        "Invalid operation: %s %s %s is not a legal operation.",
        typeString(left),
        binaryOpString(op),
        typeString(right));
    arr_push(errors, error);
}

SLType checkBinaryExpr(Array* errors, const DefMap* defMap, const LocalMap* localMap, const BinaryExpr binExpr) {
    Span span = joinSpans(getExprSpan(*binExpr.left), getExprSpan(*binExpr.right));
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

SLType checkExpr(Array* errors, const DefMap* defMap, const LocalMap* localMap, const Expr expr) {
    switch (expr.kind) {
    case exInt:
        return mkSLType("I");
    case exFloat:
        return mkSLType("F");
    case exVar: {
        SLType type;
        if (local_map_get(localMap, expr.varName.name, &type)) {
            return type;
        }
        Def def;
        if (def_map_get(defMap, expr.varName.name, &def)) {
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
                    expr.varName.span,
                    "Not a variable: %s is a %s, not a variable.",
                    expr.varName.name,
                    defKindString(def.kind));
                arr_push(errors, error);
                return ERR_SLTYPE;
            }
            }
        }
        arr_push(errors, mkError(expr.varName.span, "Undefined variable: %s is not defined.", expr.varName.name));
        return ERR_SLTYPE;
    }
    case exFnCall: {
        Ident name = expr.fnCall.name;
        Def def;
        if (def_map_get(defMap, name.name, &def)) {
            switch (def.kind) {
            case dPrim: {
                SLType type = mkSLType(def.prim);

                // TODO: check against prim signature (allow splatting? e.g. F3(xy = F2(1.0, 0.0), z = 7.0), also F3(rgb = 1.0))

                if (expr.fnCall.params.size == 0) {
                    // TODO: specialized getFnCallSpan
                    Error error = mkError(
                        getExprSpan(expr),
                        "Empty primitive constructor: at least one argument must be provided.");
                    arr_push(errors, error);
                    return type;
                }
                // NOTE: currently only scalars are supported
                Param param = arr_get(Param, expr.fnCall.params, 0);
                SLType paramType = checkExpr(errors, defMap, localMap, *param.expr);

                if (isErrType(paramType)) {
                    return type;
                }
                if (expr.fnCall.params.size != 1 || !canTypeCoerceTo(paramType, type)) {
                    // TODO: specialized getFnCallSpan
                    Error error = mkError(
                        getExprSpan(expr),
                        "Invalid primitive constructor: cannot construct a %s from these parameters.",
                        def.prim);
                    arr_push(errors, error);
                }
                return type;
            }
            case dStruct: {
                SLType returnType = typeToSLType(def.function.returnType);
                size_t argCount = def.struc.fields.size;
                // TODO: specialized getFnCallSpan
                if (!checkParameterCount(errors, getExprSpan(expr), argCount, expr.fnCall.params.size)) {
                    return returnType;
                }
                bool usedFields[argCount];
                for (size_t i = 0; i < argCount; i++) {
                    usedFields[i] = false;
                }
                for (size_t i = 0; i < argCount; i++) {
                    Param param = arr_get(Param, expr.fnCall.params, i);
                    SLType type = checkExpr(errors, defMap, localMap, *param.expr);
                    if (isErrType(type)) {
                        continue;
                    }
                    if (!param.named) {
                        Error error = mkError(
                            getExprSpan(*param.expr),
                            "Unnamed struct parameter: positional struct parameters are currently unsupported.");
                        arr_push(errors, error);
                        break;
                    }
                    size_t argIndex = findField(def.struc.fields, param.name.name);

                    if (usedFields[argIndex]) {
                        // TODO: full parameter span instead of just parameter name
                        Error error = mkError(
                            param.name.span,
                            "Duplicate named parameter: %s already used.", param.name.name);
                        arr_push(errors, error);
                    }
                    usedFields[argIndex] = true;

                    Arg arg = arr_get(Arg, def.function.args, argIndex);
                    SLType argType = typeToSLType(arg.type);
                    if (!typeEquals(type, argType)) {
                        Error error = mkError(
                            getExprSpan(*param.expr),
                            "Field type mismatch: expected %s, found %s.", typeString(argType), typeString(type));
                        arr_push(errors, error);
                    }
                }
                return returnType;
            }
            case dFunction: {
                SLType returnType = typeToSLType(def.function.returnType);
                // TODO: specialized getFnCallSpan
                if (!checkParameterCount(errors, getExprSpan(expr), def.function.args.size, expr.fnCall.params.size)) {
                    return returnType;
                }
                for (size_t i = 0; i < def.function.args.size; i++) {
                    Param param = arr_get(Param, expr.fnCall.params, i);
                    SLType type = checkExpr(errors, defMap, localMap, *param.expr);
                    if (isErrType(type)) {
                        continue;
                    }
                    if (param.named) {
                        // TODO: full parameter span instead of parameter name span
                        Error error = mkError(
                            param.name.span,
                            "Named function parameter: named function parameters are currently unsupported.");
                        arr_push(errors, error);
                        break;
                    }
                    Arg arg = arr_get(Arg, def.function.args, i);
                    SLType argType = typeToSLType(arg.type);
                    if (!typeEquals(type, argType)) {
                        Error error = mkError(
                            getExprSpan(*param.expr),
                            "Parameter type mismatch: expected %s, found %s.", typeString(argType), typeString(type));
                        arr_push(errors, error);
                    }
                }
                return returnType;
            }
            case dUniform:
            case dBuffer:
            case dImport:
            case dConstant:
                arr_push(errors, mkError(name.span, "Not a variable: %s is a %s, not a variable.", name.name, defKindString(def.kind)));
                return ERR_SLTYPE;
            }
        }
        SLType type;
        if (local_map_get(localMap, name.name, &type)) {
            arr_push(errors, mkError(name.span, "Not a function: %s is a local variable, not a function.", name.name, defKindString(def.kind)));
            return ERR_SLTYPE;
        }
        arr_push(errors, mkError(name.span, "Undefined function: %s is not defined.", name.name));
        return ERR_SLTYPE;
    }
    case exBinary:
        return checkBinaryExpr(errors, defMap, localMap, expr.binary);
    case exMember: {
        SLType type = checkExpr(errors, defMap, localMap, *expr.member.expr);
        Ident member = expr.member.member;

        if (isErrType(type)) {
            return ERR_SLTYPE;
        }
        if (isTypeArray(type)) {
            // TODO: specialized getMemberExprSpan
            // TODO: array of primitive types allows .xyzw .rgb .uv (splat) access

            Error error = mkError(
                getExprSpan(expr),
                "Array member access: array type %s does not have member %s.",
                typeString(type),
                member.name);
            arr_push(errors, error);
            return mkSLType(type.name); // return element type
        }
        // NOTE: since type is not an array, we can use type.name directly
        Def def;
        // would have already gotten a type error in the checkExpr otherwise
        assert(def_map_get(defMap, type.name, &def));

        if (def.kind != dStruct) {
            Span span = getExprSpan(*expr.member.expr);
            arr_push(errors, mkError(span, "Not a struct: %s is a %s not a struct.", type.name, defKindString(def.kind)));
            return ERR_SLTYPE;
        }
        for (size_t i = 0; i < def.struc.fields.size; i++) {
            Field field = arr_get(Field, def.struc.fields, i);
            if (strcmp(field.name.name, member.name) == 0) {
                return typeToSLType(field.type);
            }
        }
        // field not found
        Span span = getExprSpan(*expr.member.expr);
        arr_push(errors, mkError(span, "Undefined field: %s is not a field of struct %s.", member.name, type.name));
        return ERR_SLTYPE;
    }
    case exNegate: {
        SLType type = checkExpr(errors, defMap, localMap, *expr.negate.expr);
        if (isErrType(type)) {
            return ERR_SLTYPE;
        }
        if (!isTypeSigned(type.name)) {
            Span span = getExprSpan(*expr.negate.expr);
            arr_push(errors, mkError(span, "Invalid negation: -%s is invalid.", typeString(type)));
        }
        return type;
    }
    }
}

void checkStmt(Array* errors, const DefMap* defMap, LocalMap* localMap, const SLType returnType, const Stmt stmt) {
    switch (stmt.kind) {
    case stVarDecl:
        // TODO:
        break;
    case stExpr:
        checkExpr(errors, defMap, localMap, stmt.expr);
        break;
    case stAssign:
        // TODO:
        break;
    case stReturn: {
        SLType type = checkExpr(errors, defMap, localMap, stmt.returnStmt.expr);
        if (isErrType(type)) {
            return;
        }
        if (!typeEquals(type, returnType)) {
            Span span = getExprSpan(stmt.returnStmt.expr);
            Error error = mkError(
                span,
                "Mismatched type: expected %s, found %s.",
                typeString(returnType),
                typeString(type));
            arr_push(errors, error);
        }
        break;
    }
    }
}

void checkFunctionBody(Array* errors, const DefMap* defMap, const Function function) {
    LocalMap localMap = { 0 };

    for (size_t i = 0; i < function.args.size; i++) {
        Arg arg = arr_get(Arg, function.args, i);
        local_map_insert(&localMap, arg.name.name, typeToSLType(arg.type));
    }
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

// Returns an array of Errors.
Array check(File file) {
    Array errors = (Array) {};
    DefMap defMap = { 0 };

    def_map_insert(&defMap, "main", mkFunctionDef(file.main));

    // TODO: F2, F3, F4, I2, I3, I4, U2, U3, U4, B2, B3, B4, N2, N3, N4, M2, M3, M4, M2x3, M3x2, M4x2, M4x3, M2x4, M3x4

    def_map_insert(&defMap, "F", mkPrimDef("F")); // float
    def_map_insert(&defMap, "I", mkPrimDef("I")); // int
    def_map_insert(&defMap, "U", mkPrimDef("U")); // uint
    def_map_insert(&defMap, "B", mkPrimDef("B")); // bool
    def_map_insert(&defMap, "N", mkPrimDef("N")); // normalized float

    if (file.imports.size > 0) {
        Import import = arr_get(Import, file.imports, 0);
        Array* errs = &errors;
        arr_push(errs, mkWarn(import.name.span, "Imports are not yet supported."));
    }
    for (size_t i = 0; i < file.constants.size; i++) {
        Constant con = arr_get(Constant, file.constants, i);
        if (checkDuplicateDefinition(&errors, &defMap, con.name)) {
            def_map_insert(&defMap, con.name.name, mkConstantDef(con));
        }
        checkUndefinedType(&errors, &defMap, con.type);
    }
    for (size_t i = 0; i < file.structs.size; i++) {
        Struct struc = arr_get(Struct, file.structs, i);
        if (checkDuplicateDefinition(&errors, &defMap, struc.name)) {
            def_map_insert(&defMap, struc.name.name, mkStructDef(struc));
        }
        checkDuplicateFields(&errors, struc.fields);
        checkUndefinedFieldTypes(&errors, &defMap, struc.fields);
    }
    for (size_t i = 0; i < file.uniforms.size; i++) {
        Uniform uniform = arr_get(Uniform, file.uniforms, i);
        if (checkDuplicateDefinition(&errors, &defMap, uniform.name)) {
            def_map_insert(&defMap, uniform.name.name, mkUniformDef(uniform));
        }
        checkUndefinedType(&errors, &defMap, uniform.type);
    }
    for (size_t i = 0; i < file.buffers.size; i++) {
        Buffer buffer = arr_get(Buffer, file.buffers, i);
        if (checkDuplicateDefinition(&errors, &defMap, buffer.name)) {
            def_map_insert(&defMap, buffer.name.name, mkBufferDef(buffer));
        }
        checkUndefinedType(&errors, &defMap, buffer.type);
    }
    for (size_t i = 0; i < file.functions.size; i++) {
        Function function = arr_get(Function, file.functions, i);
        if (checkDuplicateDefinition(&errors, &defMap, function.name)) {
            def_map_insert(&defMap, function.name.name, mkFunctionDef(function));
        }
        checkDuplicateArgs(&errors, function.args);
        checkUndefinedArgTypes(&errors, &defMap, function.args);

        if (typeExists(function.returnType)) {
            checkUndefinedType(&errors, &defMap, function.returnType);
        }
        checkFunctionBody(&errors, &defMap, function);
    }
    checkFunctionBody(&errors, &defMap, file.main);

end:
    def_map_free(&defMap);
    return errors;
}
