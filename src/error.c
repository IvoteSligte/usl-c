#include "error.h"
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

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

// User-facing interface for strPrint as this does not need a va_list.
char* strFormat(const char* __restrict format, ...)
{
    va_list argp;
    va_start(argp, format);
    char* buffer = strPrint(format, argp);
    va_end(argp);
    return buffer;
}

Error mkError(Span span, const char* __restrict format, ...)
{
    va_list argp;
    va_start(argp, format);
    char* msg = strPrint(format, argp);
    va_end(argp);
    return (Error) { .span = span, .severity = ERROR, .msg = msg };
}

Error mkWarn(Span span, const char* __restrict format, ...)
{
    va_list argp;
    va_start(argp, format);
    char* msg = strPrint(format, argp);
    va_end(argp);
    return (Error) { .span = span, .severity = WARN, .msg = msg };
}
