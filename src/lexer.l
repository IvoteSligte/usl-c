%{
    #include "parser.h"
    #include <stdio.h>
    #include <string.h>
    #include <stdlib.h>
%}

%%

[ \n\t]   ;

[0-9]+\.[0-9]+ {
            yylval.flt = atof(yytext);
            return FLOAT;
          }

[0-9]+    {
            // TODO: check bounds
            yylval.sint = atoi(yytext);
            if (yylval.sint == 0) { printf("0-valued int.\n"); }
            return INT;
          }

[\(\)\[\]\{\}] {
            return yytext[0];
          }

"imports"    { return IMPORTS; }
"constants"  { return CONSTANTS; }
"uniforms"   { return UNIFORMS; }
"buffers"    { return BUFFERS; }
"structs"    { return STRUCTS; }
"functions"  { return FUNCTIONS; }
"main"       { return MAIN; }

'+'          { return PLUS; }
'-'          { return MINUS; }
'*'          { return STAR; }
'/'          { return SLASH; }
'=='         { return EQ; }
'!='         { return NEQ; }
'<='         { return LEQ; }
'>='         { return GEQ; }
'<'          { return LT; }
'>'          { return GT; }

[a-zA-Z][a-zA-Z0-9_] {
            // TODO: free .str
            yylval.str = strdup(yytext);
            return IDENT;
          }

.         {
            yylval.errChar = yytext[0];
            return ERROR;
          }

%%

int yywrap() {
    return 1;
}

