%{
    #include "ast.h" // TODO: separate Span since that's all this needs
    #include "lexer.h"
    #include "parser.h"
    #include <stdio.h>
    #include <string.h>
    #include <stdlib.h>

    #define YY_USER_ACTION                                                 \
        yylloc->begin = yylloc->end;                                       \
        if (yylloc->end.line == yylineno)                                 \
            yylloc->end.column += yyleng;                                 \
        else {                                                             \
            yylloc->end.line = yylineno;                                  \
            yylloc->end.column = yytext + yyleng - strrchr(yytext, '\n'); \
        }
    // TODO: lexing comments
%}

%option yylineno
%option noyywrap
%option reentrant
%option bison-bridge
%option bison-locations

%option extra-type="ScannerExtra"

%%
[ \n\t]   ;

[0]+\.[0]+ {
            // TODO: boolean literals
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
            yylval_param->str = strdup(yytext);
            return IDENT;
          }

.         {
            yyextra.invalidChar = yytext[0];
            return ERROR;
          }
%%

