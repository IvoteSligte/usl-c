#include "../check.h"
#include "../error.h"
#include "../sltype.h"
#include "env.h"

SLType checkType(Array* errors, const Env* env, Type* type) {
    arr_iter(int32_t, type->dimensions, i, dim, {
        assert(*dim >= 0);
        if (*dim == 0) {
            Error error = mkError(
                type->span,
                "Zero array dimension: array dimensionality may not be zero.");
            arr_push(errors, error);
            return SLTYPE_ERR;
        };
    });
    TypeDef def = (TypeDef) { .raw = NULL };
    if ((def.prim = getPrim(type->name.name)) != NULL) {
        goto ok;
    } else if (struct_map_get(&env->structs, type->name.name, &def.struc)) {
        goto ok;
    }
    Error error = mkError(
        type->name.span,
        "Unknown type: '%s' is not declared.",
        type->name.name);
    arr_push(errors, error);
    return SLTYPE_ERR;
ok:
    return (SLType) {
        .def = def,
        .dimensions = arr_copy(int32_t, type->dimensions),
    };
}
