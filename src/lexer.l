%{
    #include "span.h"
    #include "lexer.h"
    #include "parser.h"
    #include <stdio.h>
    #include <string.h>
    #include <stdlib.h>
    #include <stdbool.h>

    #define YY_USER_ACTION                                                 \
        yylloc->begin = yylloc->end;                                       \
        if (yylloc->end.line == yylineno)                                 \
            yylloc->end.column += yyleng;                                 \
        else {                                                             \
            yylloc->end.line = yylineno;                                  \
            yylloc->end.column = yytext + yyleng - strrchr(yytext, '\n'); \
        }

    // TODO: binary and hex integer representations
    // TODO: restrict types to PascalCase, variables/buffers to camelCase
%}

%option yylineno
%option noyywrap
%option reentrant
%option bison-bridge
%option bison-locations

%option extra-type="ScannerExtra"

DIGIT      [0-9]
ZERO_INT   [0]+
INT        {DIGIT}+
ZERO_FLOAT [0]+\.[0]+
FLOAT      {DIGIT}+\.{DIGIT}+
COMMENT    "//".*\n
WHITESPACE [ \n\t\r]
SYMBOL     [()[\]{};,=#]
IDENT      [a-zA-Z]|[a-zA-Z_][a-zA-Z0-9_]*[a-zA-Z0-9]

%%
{COMMENT}  ;

{WHITESPACE} ;

{ZERO_FLOAT} {
            yylval_param->flt = 0.0;
            return FLOAT;
          }

{FLOAT}   {
            yylval_param->flt = atof(yytext);
            // TODO: handle error
            if (yylval_param->flt == 0.0) { printf("ERROR(0.0-valued float).\n"); }
            return FLOAT;
          }

{ZERO_INT}  {
            yylval_param->sint = 0;
            return INT;
          }

{INT}     {
            yylval_param->sint = atoi(yytext);
            // TODO: handle error
            if (yylval_param->sint == 0) { printf("ERROR(0-valued int).\n"); }
            return INT;
          }

"true"    {
            yylval_param->boolean = true;
            return BOOL;
          }
"false"   {
            yylval_param->boolean = false;
            return BOOL;
          }

"imports"    { return IMPORTS; }
"constants"  { return CONSTANTS; }
"uniforms"   { return UNIFORMS; }
"buffers"    { return BUFFERS; }
"structs"    { return STRUCTS; }
"functions"  { return FUNCTIONS; }
"main"       { return MAIN; }

"return"     { return RETURN; }
"if"         { return IF; }
"for"        { return FOR; }

"+"          { return PLUS; }
"-"          { return MINUS; }
"*"          { return STAR; }
"/"          { return SLASH; }
"+="         { return PLUS_ASS; }
"-="         { return MINUS_ASS; }
"*="         { return STAR_ASS; }
"/="         { return SLASH_ASS; }
"=="         { return EQ; }
"!="         { return NEQ; }
"<="         { return LEQ; }
">="         { return GEQ; }
"<"          { return LT; }
">"          { return GT; }
"."          { return DOT; }
"&&"         { return AND; }
"||"         { return OR; }
"!"          { return NOT; }
"&"          { return AMP; }
"|"          { return BAR; }
"^"          { return CARAT; }
"~"          { return TILDE; }
"<<"         { return LSHIFT; }
">>"         { return RSHIFT; }

{SYMBOL} {
            return yytext[0];
          }

{IDENT} {
            yylval_param->str = strdup(yytext);
            return IDENT;
          }

.         {
            yyextra.invalidChar = yytext[0];
            return ERROR;
          }
%%

