#include "error.h"
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

// Number of bytes required to store a string created with FORMAT and ARGP.
// This includes the \0 byte.
size_t strPrintLen(const char* restrict format, va_list argp) {
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-truncation"
    // passing NULL to vsnprintf is well-defined
    return vsnprintf(NULL, 0, format, argp) + 1; // +1 for \0
#pragma GCC diagnostic pop
}

char* strPrint(const char* restrict format, va_list argp) {
    va_list argp_copy;
    va_copy(argp_copy, argp);
    size_t needed = strPrintLen(format, argp_copy);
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
char* strFormat(const char* restrict format, ...) {
    va_list argp;
    va_start(argp, format);
    char* buffer = strPrint(format, argp);
    va_end(argp);
    return buffer;
}

Error mkError(Span span, const char* restrict format, ...) {
    va_list argp;
    va_start(argp, format);
    char* msg = strPrint(format, argp);
    va_end(argp);
    return (Error) { .span = span, .severity = ERROR, .msg = msg };
}

Error mkWarn(Span span, const char* restrict format, ...) {
    va_list argp;
    va_start(argp, format);
    char* msg = strPrint(format, argp);
    va_end(argp);
    return (Error) { .span = span, .severity = WARN, .msg = msg };
}
