#include "env.h"

HASHMAP_DEFINE_STRING(StructMap, struct_map, const Struct*);
HASHMAP_DEFINE_STRING(FnMap, fn_map, const Function*);
HASHMAP_DEFINE_STRING(VarMap, var_map, const TypedVar*);

bool local_map_has(const LocalMap* restrict map, const char* key) {
    if (var_map_has(&map->scope, key)) {
        return true;
    } else if (map->parent != NULL) {
        return local_map_has(map->parent, key);
    } else {
        return false;
    }
}

bool local_map_get(const LocalMap* restrict map, const char* key, const TypedVar** restrict out) {
    if (var_map_get(&map->scope, key, out)) {
        return true;
    } else if (map->parent != NULL) {
        return local_map_get(map->parent, key, out);
    } else {
        return false;
    }
}

void local_map_free(LocalMap* map) {
    var_map_free(&map->scope);
    if (map->parent != NULL) {
        local_map_free(map->parent);
    }
}

bool env_has(const Env* env, const char* name)
    __attribute__((nonnull));

bool env_has(const Env* env, const char* name) {
    return struct_map_has(&env->structs, name)
        || getPrim(name) != NULL
        || fn_map_has(&env->fns, name)
        || var_map_has(&env->constants, name)
        || var_map_has(&env->buffers, name)
        || local_map_has(&env->locals, name);
}

void env_free(Env* env) {
    struct_map_free(&env->structs);
    fn_map_free(&env->fns);
    var_map_free(&env->constants);
    var_map_free(&env->buffers);
    // local map is created and freed in function.c
    assert(env->locals.parent == NULL);
}

SLType viewSLType(const Env* env, Type type) {
    TypeDef def;
    if ((def.prim = getPrim(type.name.name)) != NULL) {
        return (SLType) { .def = def, .dimensions = type.dimensions };
    }
    if (struct_map_get(&env->structs, type.name.name, &def.struc)) {
        return (SLType) { .def = def, .dimensions = type.dimensions };
    }
    return SLTYPE_ERR;
}

SLType getSLType(const Env* env, Type type) {
    SLType slType = viewSLType(env, type);
    slType.dimensions = arr_copy(int32_t, slType.dimensions);
    return slType;
}
