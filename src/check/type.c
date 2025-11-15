#include "../check.h"
#include "../error.h"
#include "../sltype.h"
#include "env.h"

SLType checkType(Array* errors, const Env* env, Type* type) {
    TypeDef def;
    if ((def.prim = getPrim(type->name.name)) != NULL) {
        return (SLType) {
            .def = def,
            .dimensions = arr_copy(int32_t, type->dimensions),
        };
    }
    if (struct_map_get(&env->structs, type->name.name, &def.struc)) {
        return (SLType) {
            .def = def,
            .dimensions = arr_copy(int32_t, type->dimensions),
        };
    }
    Error error = mkError(
        type->name.span,
        "Unknown type: '%s' is not declared.",
        type->name.name);
    arr_push(errors, error);
    return SLTYPE_ERR;
}
