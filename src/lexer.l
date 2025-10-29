%{
    #include "parser.h"
    #include <stdio.h>
    #include <string.h>
%}

%%

[0-9]+    {
            printf("INT(%s)", yytext);
            // TODO: check bounds
            yylval.sint = atoi(yytext);
            if (yylval.sint == 0) { printf("0-valued int.\n"); }
            return INT;
          }

.         {
            yylval.str = strdup(yytext);
            return ERROR;
          }

%%

int yywrap() {
    return 1;
}

