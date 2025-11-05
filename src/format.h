#pragma once

#include <stdarg.h>

char* strPrint(const char* restrict format, va_list argp);

// Returns a string created through formatting, as if using printf.
char* strFormat(const char* restrict format, ...);
