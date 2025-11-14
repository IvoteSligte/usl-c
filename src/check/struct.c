#include "../check.h"
#include "../error.h"
#include "../sltype.h"
#include "env.h"

// TODO: make checkDuplicateDefinition respect namespaces (structs, buffers, functions, variables)
//     in each check/*.c file

// Checks for an existing definition of name NAME.name and reports an error if found.
// Returns false on error.
static bool checkDuplicateDefinition(Array* errors, const Env* env, Ident name) {
    bool duplicate = env_has(env, name.name);
    if (duplicate) {
        Error error = mkError(
            name.span,
            "Duplicate definition: '%s' was already declared.",
            name.name);
        arr_push(errors, error);
    }
    return !duplicate;
}

void checkStruct(Array* errors, Env* env, Struct* struc) {
    if (checkDuplicateDefinition(errors, env, struc->name)) {
        struct_map_insert(&env->structs, struc->name.name, struc);
    }
    for (size_t i = 0; i < struc->fields.size; i++) {
        Field* field = arr_get(Field, struc->fields, i);
        Ident name = field->name;
        for (size_t j = 0; j < i; j++) {
            if (strcmp(arr_get(Field, struc->fields, j)->name.name, name.name) == 0) {
                Error error = mkError(
                    name.span,
                    "Duplicate field: '%s' was already declared.",
                    name.name);
                arr_push(errors, error);
            }
        }
        freeSLType(checkType(errors, env, &field->type));
    }
}
