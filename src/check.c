#include "check.h"
#include "error.h"
#include "hashmap.h"

typedef enum {
    dImport,
    dConstant,
    dType, // struct or primitive type
    dUniform,
    dBuffer,
    dFunction,
} DefKind;

const char* defKindString(DefKind kind)
{
    switch (kind) {
    case dImport:
        return "import";
    case dConstant:
        return "constant";
    case dType:
        return "type";
    case dUniform:
        return "uniform";
    case dBuffer:
        return "buffer";
    case dFunction:
        return "function";
    }
}

HASHMAP_DECLARE_STRING(DefMap, def_map, DefKind);
HASHMAP_DEFINE_STRING(DefMap, def_map, DefKind);

// Checks for an existing definition of name NAME.name and reports an error if found.
// Returns false on error.
bool checkDuplicateDefinition(Array* errors, DefMap* defMap, Ident name)
{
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

Ident typeName(Type type)
{
    switch (*((TypeKind*)&type)) {
    case tyIdent:
        return type.ident.ident;
    case tyArray:
        return typeName(*type.array.element);
    }
}

void checkUndefinedType(Array* errors, const DefMap* defMap, Type type)
{
    Ident name = typeName(type);
    DefKind kind;
    if (def_map_get(defMap, name.name, &kind)) {
        if (kind != dType) {
            Error error = mkError(
                name.span,
                "Not a type: '%s' is a '%s'.",
                name.name,
                defKindString(kind));
            arr_push(errors, error);
        }
    } else {
        Error error = mkError(
            name.span,
            "Unknown type: '%s' is not declared.",
            name.name);
        arr_push(errors, error);
    }
}

void checkDuplicateFields(Array* errors, const Array fields)
{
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

void checkUndefinedFieldTypes(Array* errors, const DefMap* defMap, const Array fields)
{
    for (size_t i = 0; i < fields.size; i++) {
        Field field = arr_get(Field, fields, i);
        checkUndefinedType(errors, defMap, field.type);
    }
}

// Returns an array of Errors.
Array check(File file)
{
    Array errors = (Array) {};
    DefMap defMap = { 0 };

    def_map_insert(&defMap, "main", dFunction);

    // floats
    def_map_insert(&defMap, "F", dType); // float
    def_map_insert(&defMap, "F2", dType); // vec2
    def_map_insert(&defMap, "F3", dType); // vec3
    def_map_insert(&defMap, "F4", dType); // vec4

    // signed integers
    def_map_insert(&defMap, "I", dType); // int
    def_map_insert(&defMap, "I2", dType); // vec2
    def_map_insert(&defMap, "I3", dType); // vec3
    def_map_insert(&defMap, "I4", dType); // vec4

    // unsigned integers
    def_map_insert(&defMap, "U", dType); // uint
    def_map_insert(&defMap, "U2", dType); // uvec2
    def_map_insert(&defMap, "U3", dType); // uvec3
    def_map_insert(&defMap, "U4", dType); // uvec4

    // normalized floats
    def_map_insert(&defMap, "N", dType); // normalized float
    def_map_insert(&defMap, "N2", dType); // normalized vec2
    def_map_insert(&defMap, "N3", dType); // normalized vec3
    def_map_insert(&defMap, "N4", dType); // normalized vec4

    // matrices
    def_map_insert(&defMap, "M2", dType); // mat2x2
    def_map_insert(&defMap, "M3", dType); // mat3x3
    def_map_insert(&defMap, "M4", dType); // mat4x4

    if (file.imports.size > 0) {
        Import import = arr_get(Import, file.imports, 0);
        Array* errs = &errors;
        arr_push(errs, mkWarn(import.name.span, "Imports are not yet supported."));
    }
    for (size_t i = 0; i < file.constants.size; i++) {
        Constant con = arr_get(Constant, file.constants, i);
        if (checkDuplicateDefinition(&errors, &defMap, con.name)) {
            def_map_insert(&defMap, con.name.name, dConstant);
        }
    }
    for (size_t i = 0; i < file.structs.size; i++) {
        Struct struc = arr_get(Struct, file.structs, i);
        if (checkDuplicateDefinition(&errors, &defMap, struc.name)) {
            def_map_insert(&defMap, struc.name.name, dType);
        }
        checkDuplicateFields(&errors, struc.fields);
        checkUndefinedFieldTypes(&errors, &defMap, struc.fields);
    }
    for (size_t i = 0; i < file.uniforms.size; i++) {
        Uniform uniform = arr_get(Uniform, file.uniforms, i);
        if (checkDuplicateDefinition(&errors, &defMap, uniform.name)) {
            def_map_insert(&defMap, uniform.name.name, dUniform);
        }
    }
    for (size_t i = 0; i < file.buffers.size; i++) {
        Buffer buffer = arr_get(Buffer, file.buffers, i);
        if (checkDuplicateDefinition(&errors, &defMap, buffer.name)) {
            def_map_insert(&defMap, buffer.name.name, dBuffer);
        }
    }
    for (size_t i = 0; i < file.functions.size; i++) {
        Function function = arr_get(Function, file.functions, i);
        if (checkDuplicateDefinition(&errors, &defMap, function.name)) {
            def_map_insert(&defMap, function.name.name, dFunction);
        }
    }
    def_map_free(&defMap);

    return errors;
}
