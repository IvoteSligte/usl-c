%{
    #include "lexer.h"
    #include "parser.h"
    #include <stdio.h>
    #include <string.h>
    #include <stdlib.h>

    #define YY_USER_ACTION                                                 \
        yylloc->first_line = yylloc->last_line;                            \
        yylloc->first_column = yylloc->last_column;                        \
        if (yylloc->last_line == yylineno)                                 \
            yylloc->last_column += yyleng;                                 \
        else {                                                             \
            yylloc->last_line = yylineno;                                  \
            yylloc->last_column = yytext + yyleng - strrchr(yytext, '\n'); \
        }
%}

%option yylineno
%option noyywrap
%option reentrant
%option bison-bridge
%option bison-locations

%option extra-type="ScannerExtra"

%%
[\t]      { yylloc_param->last_column = yylloc_param->first_column + 4; }

[ \n]   ;

[0]+\.[0]+ {
            yylval_param->flt = 0.0;
            return FLOAT;
          }

[0-9]+\.[0-9]+ {
            yylval_param->flt = atof(yytext);
            if (yylval_param->flt == 0.0) { printf("ERROR(0.0-valued float).\n"); }
            return FLOAT;
          }

[0]+      {
            yylval_param->sint = 0;
            return INT;
          }

[0-9]+    {
            yylval_param->sint = atoi(yytext);
            if (yylval_param->sint == 0) { printf("ERROR(0-valued int).\n"); }
            return INT;
          }

[\(\)\[\]\{\}\;,=] {
            return yytext[0];
          }

"imports"    { return IMPORTS; }
"constants"  { return CONSTANTS; }
"uniforms"   { return UNIFORMS; }
"buffers"    { return BUFFERS; }
"structs"    { return STRUCTS; }
"functions"  { return FUNCTIONS; }
"main"       { return MAIN; }

"return"     { return RETURN; }

"+"          { return PLUS; }
"-"          { return MINUS; }
"*"          { return STAR; }
"/"          { return SLASH; }
"=="         { return EQ; }
"!="         { return NEQ; }
"<="         { return LEQ; }
">="         { return GEQ; }
"<"          { return LT; }
">"          { return GT; }
"."          { return DOT; }

[a-zA-Z][a-zA-Z0-9_]* {
            // TODO: free .str
            yylval_param->str = strdup(yytext);
            return IDENT;
          }

.         {
            yyextra.invalidChar = yytext[0];
            return ERROR;
          }
%%

