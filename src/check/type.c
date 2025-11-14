#include "env.h"
#include "check.h"
#include "../error.h"

void checkType(Array* errors, const Env* env, Type* type) {
    TypeDef def;
    if (struct_map_get(&env->structs, type->name.name, &def.struc)) {
        free(type->name.name);
        type->def = def;
        return;
    }
    if ((def.prim = getPrim(type->name.name)) != NULL) {
        free(type->name.name);
        type->def = def;
        return;
    }
    Error error = mkError(
        type->name.span,
        "Unknown type: '%s' is not declared.",
        type->name.name);
    arr_push(errors, error);
    free(type->name.name);
    type->def.raw = NULL;
}
