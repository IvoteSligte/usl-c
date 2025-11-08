#pragma once

#include "array.h"
#include "ast.h"

// TODO: check that struct has at least one field

// Checks the definitions in the given file, performs name resolution,
// and returns an array of errors.
Array checkDefs(File* file);

// Checks the types of everything in the given file.
Array checkTypes(File* file);

// Checks the given file and returns an array of errors.
static inline Array check(File* file) {
    Array errors = checkDefs(file);
    if (errors.size > 0) {
        return errors;
    }
    return checkTypes(file);
}
