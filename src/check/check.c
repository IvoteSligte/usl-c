#include "check.h"

// TODO: builtin functions: normalize, length, sqrt, pow (binary op **)
//     maybe provide other functions in a glsl import
//     example: imports { glsl.uintBitsToFloat } (though this one maybe should just use a castF(raw) function)
//     also add an attribute to restrict glsl version associated with builtins: @version(420) // for version 4.20

// Returns an array of Errors.
Array check(File* file) {
    Array errors = arr_empty;
    Env env = { 0 };

    fn_map_insert(&env.fns, "main", &file->main);

    arr_iter(Import, file->imports.array, i, import, {
        checkImport(&errors, &env, import);
    });
    arr_iter(Constant, file->constants.array, i, constant, {
        checkConstant(&errors, &env, constant);
    });
    arr_iter(Struct, file->structs.array, i, struc, {
        checkStruct(&errors, &env, struc);
    });
    arr_iter(Buffer, file->buffers.array, i, buffer, {
        checkBuffer(&errors, &env, buffer);
    });
    arr_iter(Function, file->functions.array, i, function, {
        checkFunction(&errors, &env, function);
    });
    checkFunction(&errors, &env, &file->main);

end:
    env_free(&env);
    return errors;
}
