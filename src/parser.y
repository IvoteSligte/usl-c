%{
	#include <stdio.h>
	#include <stdlib.h>
	#include <stdint.h>

	void yyerror(const char*);
	int yylex();
%}

%union {
	char* str;
	int32_t sint;
}

%token INT
%token ERROR

%type<sint> input INT
%type<str> ERROR

%%

input:
	  INT 		{ $$ = $1; }
	| ERROR     {
					fprintf(
						stderr,
						"Lexical error at %d:%d-%d:%d.\n",
						@1.first_line,
						@1.first_column,
						@1.last_line,
						@1.last_column
					);
					yyerrok;
				}
	;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Error: %s\n", s);
}
