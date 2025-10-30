%{
	#include <stdio.h>
	#include <stdlib.h>
	#include <stdint.h>
    #include "lexer.h"
    #include "ast.h"
%}

%code requires {
    #include "ast.h"
	#include "array.h"
	#include "alloc.h"
}

%code {
	int yylex(YYSTYPE *yylval_param, YYLTYPE *yylloc_param, yyscan_t scanner);
	void yyerror(YYLTYPE *yylloc, yyscan_t scanner, const char *s);
}

%define api.pure full
%define parse.error verbose
%lex-param   { yyscan_t scanner }
%parse-param { yyscan_t scanner }
%locations

%union {
	char* str;
	int32_t sint;
	float flt;
	Ident ident;
	Type type;
	Array array;
	Struct struc;
	Expr expr;
	Arg arg;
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
%left DOT

%token FLOAT
%token INT
%token IDENT

%token ERROR

%type<sint> INT
%type<flt> FLOAT
%type<str> IDENT

%type<ident> ident
%type<type> type

%type<array> imports import_decls
             constants constant_decls
             structs struct_decls field_decls
             uniforms uniform_decls
             buffers buffer_decls
             functions function_decls opt_function_args function_args
             stmts
             opt_function_params function_params

%type<struc> struct_decl

%type<expr> expr binary_expr

%type<arg> function_arg

%%

input:
	  imports constants structs uniforms buffers functions main
				{ }
	| ERROR     {
					fprintf(
						stderr,
						"Lexical error at %d:%d-%d:%d on char '%c'.\n",
						@1.first_line,
						@1.first_column,
						@1.last_line,
						@1.last_column,
						yyget_extra(scanner).invalidChar
					);
					yyerrok;
				}
	;

ident:
	  IDENT {
				// cast to Span which has the same fields
				// TODO: just use Span or YYLLOC directly
				$$ = (Ident){ .span = *(Span*)&(@1), .name = $<str>1 };
			}
	;

type:
	  ident { $$ = mkIdentType($1); }
	| type '[' INT ']' { $$ = mkArrayType($1, $3); }
	;

imports:
	  IMPORTS '{' import_decls '}'  { $$ = $3; }
	;

import_decls:
	  %empty { $$ = (Array) {}; }
	| import_decls ident ';' { $$ = arr_add($1, $2); }
	;

constants:
	  CONSTANTS '{' constant_decls '}'  { $$ = $3; }
	;

constant_decls:
	  %empty { $$ = (Array) {}; }
	| constant_decls ident type '=' expr ';' {
			arr_add($1, ((Constant) { .name = $2, .type = $3, .value = $5 }));
		}
	;

structs:
	  STRUCTS '{' struct_decls '}'  { $$ = $3; }
	;

struct_decls:
	  %empty { $$ = (Array) {}; }
	| struct_decls struct_decl { }
	;

struct_decl:
	  ident '{' field_decls '}' { $$ = (Struct) { .name = $1, .fields = $3 }; }
	;

field_decls:
	  %empty { $$ = (Array) {}; }
	| field_decls field_decl { }
	;

field_decl:
	  ident type ';' { }
	;

uniforms:
	  UNIFORMS '{' uniform_decls '}'  { }
	;

uniform_decls:
	  %empty { $$ = (Array) {}; }
	| uniform_decls uniform_decl { }
	;

uniform_decl:
	  ident type ';' { }
	;

buffers:
	  BUFFERS '{' buffer_decls '}'  { }
	;

buffer_decls:
	  %empty { $$ = (Array) {}; }
	| buffer_decls buffer_decl { }
	;

buffer_decl:
	  ident type ';' { }
	;

functions:
	  FUNCTIONS '{' function_decls '}'  { }
	;

function_decls:
	  %empty { $$ = (Array) {}; }
	| function_decls function_decl { }
	;

function_decl:
	  ident '(' opt_function_args ')' '{' stmts '}' { }
	| ident '(' opt_function_args ')' type '{' stmts '}' { }
	;

opt_function_args:
	  %empty { $$ = (Array) {}; }
	| function_args { }
	;

function_args:
	  function_arg { $$ = arr_one($1); }
	| function_args ',' function_arg { $$ = arr_add($1, $3); }
	;

function_arg:
	  ident type { $$ = (Arg) { .name = $1, .type = $2 }; }
	;

stmts:
	  %empty { $$ = (Array) {}; }
	| stmts stmt { }
	| error ';' { yyerrok; }
	;

stmt:
	  ident type '=' expr ';' { }
	| expr ';' { }
	| ident '=' expr ';' { }
	| RETURN expr ';' { }
	;

expr:
	  INT { }
	| FLOAT { }
	| ident { }
	| '(' expr ')' { }
	| ident '(' opt_function_params ')' { }
	| binary_expr { }
	| expr DOT ident { }
	| MINUS expr %prec UMINUS { }
	;

opt_function_params:
	  %empty { $$ = (Array) {}; }
	| function_params { }
	;

function_params:
	  function_param { }
	| function_params ',' function_param { }
	;

function_param:
	  expr { }
	| ident '=' expr { }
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
