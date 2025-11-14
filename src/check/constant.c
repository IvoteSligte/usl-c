#include "../check.h"
#include "../error.h"
#include "../sltype.h"
#include "env.h"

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

// TODO: check that constant.expr is evaluatable at compile-time
void checkConstant(Array* errors, Env* env, Constant* constant) {
    if (checkDuplicateDefinition(errors, env, constant->var.name)) {
        var_map_insert(&env->constants, constant->var.name.name, &constant->var);
    }
    freeSLType(checkType(errors, env, &constant->var.type));
}
