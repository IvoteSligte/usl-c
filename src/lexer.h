#pragma once

#ifndef YY_TYPEDEF_YY_SCANNER_T
#define YY_TYPEDEF_YY_SCANNER_T
typedef void* yyscan_t;
#endif

int yylex_init(yyscan_t* scanner);
int yylex_destroy(yyscan_t scanner);
