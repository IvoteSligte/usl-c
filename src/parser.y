%{
	#include <stdio.h>
	#include <stdlib.h>
	#include <stdint.h>
    #include "lexer.h"
    #include "ast.h"
%}

%code requires {
    #include "make_ast.h"
	#include "array.h"
	#include "alloc.h"
	#include <string.h>
}

%code {
	int yylex(YYSTYPE *yylval_param, YYLTYPE *yylloc_param, yyscan_t scanner);
	void yyerror(YYLTYPE *yylloc, yyscan_t scanner, File*, const char *s);
}

%define api.pure full
%define parse.error verbose
%lex-param   { yyscan_t scanner }
%parse-param { yyscan_t scanner }
%parse-param { File* output }
%locations

%union {
	char* str;
	int32_t sint;
	float flt;
	Ident ident;
	Type type;
	File file;
	Array array;
	Struct struc;
	Expr expr;
	Stmt stmt;
	Arg arg;
	Field field;
	Uniform uniform;
	Buffer buffer;
	Param param;
	Function func;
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
%type<stmt> stmt
%type<param> function_param
%type<func> function_decl main
%type<arg> function_arg
%type<type> return_type
%type<field> field_decl
%type<uniform> uniform_decl
%type<buffer> buffer_decl

%%

input:
	  imports constants structs uniforms buffers functions main {
			*output = (File) {
				.imports = $1,
				.constants = $2,
				.structs = $3,
				.uniforms = $4,
				.buffers = $5,
				.functions = $6,
				.main = $7,
			};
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
	  ident { $$ = mkType($1); }
	| type '[' INT ']' {
			int32_t dim = $3; // checks type
			$$ = mkArrayType($1.name, arr_add($1.dimensions, dim));
		}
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
	| struct_decls struct_decl { $$ = arr_add($1, $2); }
	;

struct_decl:
	  ident '{' field_decls '}' { $$ = (Struct) { .name = $1, .fields = $3 }; }
	;

field_decls:
	  %empty { $$ = (Array) {}; }
	| field_decls field_decl { $$ = arr_add($1, $2); }
	;

field_decl:
	  ident type ';' { $$ = (Field) { .name = $1, .type = $2 }; }
	;

uniforms:
	  UNIFORMS '{' uniform_decls '}'  { $$ = $3; }
	;

uniform_decls:
	  %empty { $$ = (Array) {}; }
	| uniform_decls uniform_decl { $$ = arr_add($1, $2); }
	;

uniform_decl:
	  ident type ';' { $$ = (Uniform) { .name = $1, .type = $2 }; }
	;

buffers:
	  BUFFERS '{' buffer_decls '}'  { $$ = $3; }
	;

buffer_decls:
	  %empty { $$ = (Array) {}; }
	| buffer_decls buffer_decl { $$ = arr_add($1, $2); }
	;

buffer_decl:
	  ident type ';' { $$ = (Buffer) { .name = $1, .type = $2 }; }
	;

functions:
	  FUNCTIONS '{' function_decls '}'  { $$ = $3; }
	;

function_decls:
	  %empty { $$ = (Array) {}; }
	| function_decls function_decl { $$ = arr_add($1, $2); }
	;

function_decl:
	  ident '(' opt_function_args ')' return_type '{' stmts '}' {
			$$ = (Function) {
				.name = $1,
				.args = $3,
				.returnType = $5,
				.stmts = $7,
			};
		}
	;

return_type:
	  %empty { $$ = mkNoType(); }
	| type { $$ = $1; }
	;

opt_function_args:
	  %empty { $$ = (Array) {}; }
	| function_args { $$ = $1; }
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
	| stmts stmt { $$ = arr_add($1, $2); }
	| error ';' { yyerrok; }
	;

stmt:
	  ident type '=' expr ';' { $$ = mkVarDecl($1, $2, $4); }
	| expr ';' { $$ = mkExprStmt($1); }
	| ident '=' expr ';' { $$ = mkAssign($1, $3); }
	| RETURN expr ';' { $$ = mkReturn($2); }
	;

expr:
	  INT { $$ = mkIntExpr($1); }
	| FLOAT { $$ = mkFloatExpr($1); }
	| ident { $$ = mkVarExpr($1); }
	| '(' expr ')' { $$ = $2; }
	| ident '(' opt_function_params ')' { $$ = mkFnCall($1, $3); }
	| binary_expr { $$ = $1; }
	| expr DOT ident { $$ = mkMemberExpr($1, $3); }
	| MINUS expr %prec UMINUS { $$ = mkNegate($2); }
	;

opt_function_params:
	  %empty { $$ = (Array) {}; }
	| function_params { $$ = $1; }
	;

function_params:
	  function_param { $$ = arr_one($1); }
	| function_params ',' function_param { $$ = arr_add($1, $3); }
	;

function_param:
	  expr { $$ = mkParam($1); }
	| ident '=' expr { $$ = mkNamedParam($1, $3); }
	;

binary_expr:
	  expr PLUS expr  { $$ = mkBinaryExpr(opAdd, $1, $3); }
	| expr MINUS expr { $$ = mkBinaryExpr(opSub, $1, $3); }
	| expr STAR expr  { $$ = mkBinaryExpr(opMul, $1, $3); }
	| expr SLASH expr { $$ = mkBinaryExpr(opDiv, $1, $3); }
	| expr EQ expr    { $$ = mkBinaryExpr(opEq, $1, $3); }
	| expr NEQ expr   { $$ = mkBinaryExpr(opNeq, $1, $3); }
	| expr LEQ expr   { $$ = mkBinaryExpr(opLeq, $1, $3); }
	| expr GEQ expr   { $$ = mkBinaryExpr(opGeq, $1, $3); }
	| expr LT expr    { $$ = mkBinaryExpr(opLt, $1, $3); }
	| expr GT expr    { $$ = mkBinaryExpr(opGt, $1, $3); }
	;

main:
	  MAIN '{' stmts '}' {
			$$ = (Function) {
				.name = (Ident) {
					// TODO: get rid of funky cast
					.span = *(Span*)&(@1),
					.name = strdup("main"),
				},
				.args = (Array) { .size = 0 },
				.returnType = mkNoType(),
				.stmts = $3,
			};
		}
	;

%%

void yyerror(YYLTYPE *yylloc, yyscan_t scanner, File*, const char *s) {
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
