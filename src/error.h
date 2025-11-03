#include "ast.h"

typedef enum {
    WARN,
    ERROR,
} Severity;

typedef struct {
    Span span;
    Severity severity;
    char* msg;
} Error;

// Returns a string created through formatting, as if using printf.
char* strFormat(const char* __restrict format, ...);

// Makes an Error with severity ERROR
Error mkError(Span span, const char* __restrict format, ...);

// Makes an Error with severity WARN
Error mkWarn(Span span, const char* __restrict format, ...);
