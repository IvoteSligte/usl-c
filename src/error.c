#include "error.h"
#include "format.h"
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>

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

void freeError(Error* error) {
    free(error->msg);
}
