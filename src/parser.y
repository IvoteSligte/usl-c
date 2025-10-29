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
	float flt;
	char errChar;
}

%locations
%define parse.error verbose

%token IMPORTS
%token UNIFORMS
%token BUFFERS
%token STRUCTS
%token FUNCTIONS
%token MAIN

%token FLOAT
%token INT
%token IDENT

%token ERROR

%type<sint> INT
%type<flt> FLOAT
%type<str> IDENT
%type<errChar> ERROR

%%

input:
	  imports uniforms buffers structs functions main
				{ }
	| ERROR     {
					fprintf(
						stderr,
						"Lexical error at %d:%d-%d:%d on char '%c'.\n",
						@1.first_line,
						@1.first_column,
						@1.last_line,
						@1.last_column,
						$<errChar>1
					);
					yyerrok;
				}
	;

imports:
	  IMPORTS '{' '}'  { }
	;

uniforms:
	  UNIFORMS '{' '}'  { }
	;

buffers:
	  BUFFERS '{' '}'  { }
	;

structs:
	  STRUCTS '{' '}'  { }
	;

functions:
	  FUNCTIONS '{' '}'  { }
	;

main:
	  MAIN '{' '}' { }
	;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Error: %s\n", s);
}
