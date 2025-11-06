#pragma once

#include <stdio.h>

#ifndef YY_TYPEDEF_YY_SCANNER_T
#define YY_TYPEDEF_YY_SCANNER_T
typedef void* yyscan_t;
#endif

typedef struct {
    char invalidChar;
} ScannerExtra;

ScannerExtra yyget_extra(yyscan_t scanner);
int yylex_init(yyscan_t* scanner);
int yylex_init_extra(ScannerExtra extra, yyscan_t* scanner);
int yylex_destroy(yyscan_t scanner);
void yyset_in(FILE* file, yyscan_t scanner);
