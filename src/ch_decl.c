#include "ch_decl.h"
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>

char* strPrint(const char* __restrict format, va_list argp)
{
    va_list argp_copy;
    va_copy(argp_copy, argp);
    size_t needed = vsnprintf(NULL, 0, format, argp_copy) + 1; // +1 for \0
    va_end(argp_copy);
    if (needed < 0)
        abort();
    char* buffer = malloc(needed);
    if (buffer == NULL)
        abort();
    vsprintf(buffer, format, argp);
    return buffer;
}

DeclError mkError(Span span, const char* __restrict format, ...)
{
    va_list argp;
    va_start(argp, format);
    char* msg = strPrint(format, argp);
    va_end(argp);
    return (DeclError) { .span = span, .msg = msg };
}

// Returns an array of Errors.
Array checkDeclarations(File file)
{
    Array errors = (Array) {};

    if (file.imports.size > 0) {
        Import import = arr_get(Import, file.imports, 0);
        arr_push(errors, mkError(import.name.span, "Import defined: '%s'", import.name.name));
    }
    return errors;
}
