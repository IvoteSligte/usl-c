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
	  UNIFORMS '{' uniform_stmts '}'  { }
	;

uniform_stmts:
	  %empty { }
	| uniform_stmts uniform_stmt { }
	;

uniform_stmt:
	  IDENT type ';' { }
	;

buffers:
	  BUFFERS '{' buffer_stmts '}'  { }
	;

buffer_stmts:
	  %empty { }
	| buffer_stmts buffer_stmt { }
	;

buffer_stmt:
	  IDENT type ';' { }
	;

structs:
	  STRUCTS '{' struct_stmts '}'  { }
	;

struct_stmts:
	  %empty { }
	| struct_stmts struct_stmt { }
	;

struct_stmt:
	  IDENT '{' field_stmts '}' { }
	;

field_stmts:
	  %empty { }
	| field_stmts field_stmt { }
	;

field_stmt:
	  IDENT type ';' { }
	;

functions:
	  FUNCTIONS '{' stmts '}'  { }
	;

stmts:
	  %empty { }
	| stmts stmt { }
	;

stmt:
	  var_stmt { }
	| expr ';' { }
	;

var_stmt:
	  IDENT type '=' expr ';' { }
	;

expr:
	  INT { }
	| '(' expr ')' { }
	| tuple { }
	| function_call { }
	;

tuple:
	  '(' ')'
	| '(' tuple_elems ')'
	;

tuple_elems:
	  expr { }
	| tuple_elems ',' expr { }
	;

function_call:
	  IDENT '(' ')' { }
	| IDENT '(' function_params ')' { }
	;

function_params:
	  function_param { }
	| function_params ',' function_param { }
	;

function_param:
	  expr { }
	| IDENT '=' expr { }
	;

main:
	  MAIN '{' stmts '}' { }
	;

type:
	  IDENT { }
	;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Error: %s\n", s);
}
