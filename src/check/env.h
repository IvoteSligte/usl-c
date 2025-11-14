#pragma once

#include "ast.h"
#include <hashmap.h>

HASHMAP_DECLARE_STRING(StructMap, struct_map, const Struct*);
HASHMAP_DEFINE_STRING(StructMap, struct_map, const Struct*);
HASHMAP_DECLARE_STRING(FnMap, fn_map, const Function*);
HASHMAP_DEFINE_STRING(FnMap, fn_map, const Function*);
HASHMAP_DECLARE_STRING(VarMap, var_map, const TypedVar*);
HASHMAP_DEFINE_STRING(VarMap, var_map, const TypedVar*);

typedef struct LocalMap {
    // Map of the surrounding scope, may be NULL.
    struct LocalMap* parent;
    // Map of locals *only* declared in the current scope.
    VarMap scope;
} LocalMap;

// Returns true if the key is in the map.
bool local_map_has(const LocalMap* restrict map, const char* key)
    __attribute__((nonnull));

// Returns NULL if the key is not in the map.
bool local_map_get(const LocalMap* restrict map, const char* key, const TypedVar** restrict out)
    __attribute__((nonnull));

bool local_map_get(const LocalMap* restrict map, const char* key, const TypedVar** restrict out)
    __attribute__((nonnull));

void local_map_free(LocalMap* map)
    __attribute__((nonnull));

typedef struct {
    StructMap structs;
    FnMap fns;
    VarMap constants;
    VarMap buffers;
    LocalMap locals;
} Env;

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
    local_map_free(&env->locals);
}
