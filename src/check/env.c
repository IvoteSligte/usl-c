#include "env.h"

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
    local_map_free(map->parent);
}
