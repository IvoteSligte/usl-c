#include "check.h"
#include "error.h"

// Returns an array of Errors.
Array check(File file)
{
    Array errors = (Array) {};

    if (file.imports.size > 0) {
        Import import = arr_get(Import, file.imports, 0);
        arr_push(errors, mkError(import.name.span, "Imports are not yet supported. Ignoring: '%s'", import.name.name));
    }
    return errors;
}
