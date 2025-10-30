%{
	#include <stdio.h>
	#include <stdlib.h>
	#include <stdint.h>
    #include "lexer.h"
	#include "parser.h"

	void yyerror(YYLTYPE *yylloc, yyscan_t scanner, const char *s);
%}

%define api.pure full
%define parse.error verbose
%lex-param   { yyscan_t scanner }
%parse-param { yyscan_t scanner }
%locations

%union {
	char* str;
	int32_t sint;
	float flt;
	char errChar;
}

%token IMPORTS
%token CONSTANTS
%token UNIFORMS
%token BUFFERS
%token STRUCTS
%token FUNCTIONS
%token MAIN

%token RETURN

%token PLUS
%token MINUS
%token STAR
%token SLASH
%token EQ
%token NEQ
%token LEQ
%token GEQ
%token LT
%token GT

%token UMINUS

%nonassoc EQ
%nonassoc NEQ
%nonassoc LEQ
%nonassoc GEQ
%nonassoc LT
%nonassoc GT
%left PLUS
%left MINUS
%left STAR
%left SLASH
%right UMINUS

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
	  imports constants uniforms buffers structs functions main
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
	  IMPORTS '{' import_decls '}'  { }
	;

import_decls:
	  %empty { }
	| import_decls IDENT ';' { }
	;

constants:
	  CONSTANTS '{' constant_decls '}'  { }
	;

constant_decls:
	  %empty { }
	| constant_decls var_decl { }
	;

uniforms:
	  UNIFORMS '{' uniform_decls '}'  { }
	;

uniform_decls:
	  %empty { }
	| uniform_decls uniform_decl { }
	;

uniform_decl:
	  IDENT type ';' { }
	;

buffers:
	  BUFFERS '{' buffer_decls '}'  { }
	;

buffer_decls:
	  %empty { }
	| buffer_decls buffer_decl { }
	;

buffer_decl:
	  IDENT type ';' { }
	;

structs:
	  STRUCTS '{' struct_decls '}'  { }
	;

struct_decls:
	  %empty { }
	| struct_decls struct_decl { }
	;

struct_decl:
	  IDENT '{' field_decls '}' { }
	;

field_decls:
	  %empty { }
	| field_decls field_decl { }
	;

field_decl:
	  IDENT type ';' { }
	;

functions:
	  FUNCTIONS '{' function_decls '}'  { }
	;

function_decls:
	  %empty { }
	| function_decls function_decl { }
	;

function_decl:
	  IDENT '(' opt_function_args ')' '{' stmts '}' { }
	| IDENT '(' opt_function_args ')' type '{' stmts '}' { }
	;

opt_function_args:
	  %empty { }
	| function_args { }
	;

function_args:
	  function_arg { }
	| function_args ',' function_arg { }
	;

function_arg:
	  IDENT type { }
	;

stmts:
	  %empty { }
	| stmts stmt { }
	| error ';' { yyerrok; }
	;

stmt:
	  var_decl { }
	| expr ';' { }
	| IDENT '=' expr ';' { }
	| RETURN expr ';' { }
	;

var_decl:
	  typed_var '=' expr ';' { }
	;

typed_var:
	  IDENT type { }
	;

expr:
	  INT { }
	| FLOAT { }
	| IDENT { }
	| '(' expr ')' { }
	| tuple { }
	| function_call { }
	| binary_expr { }
	| MINUS expr %prec UMINUS
	;

tuple:
	'(' tuple_elems ')'
	;

tuple_elems:
	  expr ',' expr { }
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

binary_expr:
	  expr PLUS expr { }
	| expr MINUS expr { }
	| expr STAR expr { }
	| expr SLASH expr { }
	| expr EQ expr { }
	| expr NEQ expr { }
	| expr LEQ expr { }
	| expr GEQ expr { }
	| expr LT expr { }
	| expr GT expr { }
	;

main:
	  MAIN '{' stmts '}' { }
	;

type:
	  IDENT { }
	| IDENT '[' INT ']' { }
	;

%%

void yyerror(YYLTYPE *yylloc, yyscan_t scanner, const char *s) {
	ScannerExtra extra = yyget_extra(scanner);

	if (extra.invalidChar != '\0') {
	    fprintf(
			stderr,
			"Error(%d:%d): invalid character '%c'\n",
			yylloc->first_line,
			yylloc->first_column,
			extra.invalidChar
		);
		return;
	}
    fprintf(
		stderr,
		"Error(%d:%d-%d:%d): %s\n",
		yylloc->first_line,
		yylloc->first_column,
		yylloc->last_line,
		yylloc->last_column,
		s
	);
}
