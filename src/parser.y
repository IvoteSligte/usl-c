%{
	#include <stdio.h>
	#include <stdlib.h>
	#include <stdint.h>
    #include "lexer.h"
    #include "ast.h"

	# define YYLLOC_DEFAULT(Cur, Rhs, N) {                    \
	  if (N)                                                  \
	    {                                                     \
	      (Cur).begin = YYRHSLOC(Rhs, 1).begin;               \
	      (Cur).end = YYRHSLOC(Rhs, N).end;                   \
	    }                                                     \
	  else                                                    \
	    {                                                     \
	      (Cur).begin = (Cur).end = YYRHSLOC(Rhs, 0).end;     \
	    }                                                     \
	}
%}

%code requires {
    #include "make_ast.h"
	#include "free_ast.h"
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
%define api.location.type { Span }

%union {
	char* str;
	int32_t sint;
	bool boolean;
	float flt;
	Ident ident;
	Type type;
	Array stmtArray;
	Array importArray;
	Array constantArray;
	Array structArray;
	Array fieldArray;
	Array bufferArray;
	Array functionArray;
	Array argArray;
	Array paramArray;
	Array propArray;
	VarDecl varDecl;
	Assign assign;
	Expr expr;
	Stmt stmt;
	TypedVar var;
	Import import;
	Constant constant;
	Struct struc;
	Buffer buffer;
	Param param;
	Prop prop;
	Function func;
    Imports imports;
    Constants constants;
    Structs structs;
    Buffers buffers;
    Functions functions;
}

%token IMPORTS
%token CONSTANTS
%token BUFFERS
%token STRUCTS
%token FUNCTIONS
%token MAIN

%token RETURN
%token IF
%token FOR

%token PLUS
%token MINUS
%token STAR
%token SLASH
%token PLUS_ASS
%token MINUS_ASS
%token STAR_ASS
%token SLASH_ASS
%token EQ
%token NEQ
%token LEQ
%token GEQ
%token LT
%token GT
%token AND
%token OR
%token NOT
%token AMP
%token BAR
%token CARAT
%token TILDE
%token LSHIFT
%token RSHIFT

%token UMINUS

%left OR
%left AND
%left BAR
%left CARAT
%left AMP
%nonassoc EQ NEQ
%nonassoc LT GT LEQ GEQ
%left LSHIFT RSHIFT
%left PLUS MINUS
%left STAR SLASH
%right '#'
%precedence UMINUS NOT TILDE
%precedence '['
%left DOT

%token INT
%token FLOAT
%token BOOL
%token IDENT

%token ERROR

%type<sint> INT
%type<flt> FLOAT
%type<boolean> BOOL
%type<str> IDENT

%type<ident> ident

%type<importArray> import_decls
%type<constantArray> constant_decls
%type<structArray> struct_decls
%type<fieldArray> field_decls
%type<bufferArray> buffer_decls
%type<functionArray> function_decls
%type<argArray> opt_function_args function_args
%type<paramArray> opt_function_params function_params
%type<propArray> opt_construct_props construct_props

%type<stmtArray> stmts

%type<varDecl> var_decl
%type<assign> assign
%type<expr> expr binary_expr
%type<stmt> stmt
%type<param> function_param
%type<prop> construct_prop
%type<type> array_type type return_type
%type<var> field_decl typed_var
%type<import> import_decl
%type<constant> constant_decl
%type<struc> struct_decl
%type<buffer> buffer_decl
%type<func> function_decl main
%type<imports> imports
%type<constants> constants
%type<structs> structs
%type<buffers> buffers
%type<functions> functions

%destructor { free($$); } IDENT
%destructor { freeIdent($$); } <ident>
%destructor { freeType($$); } <type>
%destructor { freeVarDecl($$); } <varDecl>
%destructor { freeAssign($$); } <assign>
%destructor { freeExpr($$); } <expr>
%destructor { freeStmt($$); } <stmt>
%destructor { freeTypedVar($$); } <var>
%destructor { freeImport($$); } <import>
%destructor { freeConstant($$); } <constant>
%destructor { freeStruct($$); } <struc>
%destructor { freeBuffer($$); } <buffer>
%destructor { freeParam($$); } <param>
%destructor { freeProp($$); } <prop>
%destructor { freeFunction($$); } <func>
%destructor { arr_free(Stmt, $$, freeStmt); } <stmtArray>
%destructor { arr_free(Import, $$, freeImport); } <importArray>
%destructor { arr_free(Constant, $$, freeConstant); } <constantArray>
%destructor { arr_free(Struct, $$, freeStruct); } <structArray>
%destructor { arr_free(Field, $$, freeField); } <fieldArray>
%destructor { arr_free(Buffer, $$, freeBuffer); } <bufferArray>
%destructor { arr_free(Function, $$, freeFunction); } <functionArray>
%destructor { arr_free(Arg, $$, freeArg); } <argArray>
%destructor { arr_free(Param, $$, freeParam); } <paramArray>
%destructor { arr_free(Prop, $$, freeProp); } <propArray>
%destructor { arr_free(Import, $$.array, freeImport); } <imports>
%destructor { arr_free(Constant, $$.array, freeConstant); } <constants>
%destructor { arr_free(Struct, $$.array, freeStruct); } <structs>
%destructor { arr_free(Buffer, $$.array, freeBuffer); } <buffers>
%destructor { arr_free(Function, $$.array, freeFunction); } <functions>

%%

input:
	  imports constants structs buffers functions main {
			*output = (File) {
				.imports = $1,
				.constants = $2,
				.structs = $3,
				.buffers = $4,
				.functions = $5,
				.main = $6,
			};
		}
	;

ident:
	  IDENT { $$ = mkIdent(@1, $<str>1); }
	;

array_type:
	  '[' INT ']' type {
			// TODO: allow arbitrary (constant) expressions as array dims
			int32_t dim = $2; // checks type
			$$ = mkArrayType(@$, arr_add($4.dimensions, dim), $4.name);
		}
	;

type:
	  ident { $$ = mkType(@$, $1); }
	| array_type { $$ = $1; }
	;

typed_var:
	  ident type { $$ = mkTypedVar(@$, $1, $2); }
	;

imports:
	  IMPORTS '{' import_decls '}'  { $$ = mkImports(@$, $3); }
	;

import_decls:
	  %empty { $$ = arr_empty; }
	| import_decls import_decl {
		$$ = arr_add($1, $2);
		}
	;

import_decl:
	  ident ';' { $$ = mkImport(@$, $1); }
	;

constants:
	  CONSTANTS '{' constant_decls '}'  { $$ = mkConstants(@$, $3); }
	;

constant_decls:
	  %empty { $$ = arr_empty; }
	| constant_decls constant_decl { $$ = arr_add($1, $2); }
	;

constant_decl:
	  typed_var '=' expr ';' { $$ = mkConstant(@$, $1, $3); }
	;

structs:
	  STRUCTS '{' struct_decls '}'  { $$ = mkStructs(@$, $3); }
	;

struct_decls:
	  %empty { $$ = arr_empty; }
	| struct_decls struct_decl { $$ = arr_add($1, $2); }
	;

struct_decl:
	  ident '{' field_decls '}' { $$ = mkStruct(@$, $1, $3); }
	;

field_decls:
	  %empty { $$ = arr_empty; }
	| field_decls field_decl { $$ = arr_add($1, $2); }
	;

field_decl:
	  typed_var ';' { $$ = $1; }
	;

buffers:
	  BUFFERS '{' buffer_decls '}'  { $$ = mkBuffers(@$, $3); }
	;

buffer_decls:
	  %empty { $$ = arr_empty; }
	| buffer_decls buffer_decl { $$ = arr_add($1, $2); }
	;

buffer_decl:
	  typed_var ';' { $$ = mkBuffer(@$, $1); }
	;

functions:
	  FUNCTIONS '{' function_decls '}'  { $$ = mkFunctions(@$, $3); }
	;

function_decls:
	  %empty { $$ = arr_empty; }
	| function_decls function_decl { $$ = arr_add($1, $2); }
	;

function_decl:
	  ident '(' opt_function_args ')' return_type '{' stmts '}' {
			$$ = mkFunction(@$, $1, $3, $5, $7);
		}
	;

return_type:
	  %empty { $$ = mkNoType(); }
	| type { $$ = $1; }
	;

opt_function_args:
	  %empty { $$ = arr_empty; }
	| function_args { $$ = $1; }
	;

function_args:
	  typed_var { $$ = arr_one($1); }
	| function_args ',' typed_var { $$ = arr_add($1, $3); }
	;

stmts:
	  %empty     { $$ = arr_empty; }
	| stmts stmt { $$ = arr_add($1, $2); }
	;

stmt:
	  var_decl ';'		  { $$ = mkVarDeclStmt(@$, $1); }
	| expr ';'            { $$ = mkExprStmt(@$, $1); }
	| assign ';'  		  { $$ = mkAssignStmt(@$, $1); }
	| RETURN ';'          { $$ = mkEmptyReturn(@$); }
	| RETURN expr ';'     { $$ = mkReturn(@$, $2); }
	| IF '(' expr ')' '{' stmts '}' {
			$$ = mkIfStmt(@$, $3, $6);
		}
	| FOR '(' var_decl ';' expr ';' assign ')' '{' stmts '}' {
			$$ = mkForLoop(@$, $3, $5, $7, $10);
		}
	;

var_decl:
	  typed_var '=' expr { $$ = mkVarDecl(@$, $1, $3); }
	;

assign:
	  expr '=' expr  	   { $$ = mkAssign(@$, assNormal, $1, $3); }
	| expr PLUS_ASS expr   { $$ = mkAssign(@$, assAdd, $1, $3); }
	| expr MINUS_ASS expr  { $$ = mkAssign(@$, assSub, $1, $3); }
	| expr STAR_ASS expr   { $$ = mkAssign(@$, assMul, $1, $3); }
	| expr SLASH_ASS expr  { $$ = mkAssign(@$, assDiv, $1, $3); }
	;

expr:
	  INT   { $$ = mkIntExpr(@$, $1); }
	| FLOAT { $$ = mkFloatExpr(@$, $1); }
	| BOOL  { $$ = mkBoolExpr(@$, $1); }
	| ident { $$ = mkVarExpr($1); }
	| '(' expr ')' { $$ = $2; }
	| ident '(' opt_function_params ')' { $$ = mkFnCall(@$, $1, $3); }
	| ident '{' opt_construct_props '}' { $$ = mkConstruct(@$, $1, $3); }
	| binary_expr { $$ = $1; }
	| expr DOT ident { $$ = mkMemberExpr(@$, $1, $3); }
	| expr '[' expr ']' { $$ = mkIndexExpr(@$, $1, $3); }
	| INT '#' expr { $$ = mkRepeat(@$, $1, $3); }
	| MINUS expr %prec UMINUS { $$ = mkUnaryExpr(@$, opNeg, $2); }
	| NOT expr { $$ = mkUnaryExpr(@$, opNot, $2); }
	| TILDE expr { $$ = mkUnaryExpr(@$, opFlip, $2); }
	;

opt_function_params:
	  %empty { $$ = arr_empty; }
	| function_params { $$ = $1; }
	;

function_params:
	  function_param { $$ = arr_one($1); }
	| function_params ',' function_param { $$ = arr_add($1, $3); }
	;

function_param:
	  expr { $$ = mkParam(@$, $1); }
	;

opt_construct_props:
	  %empty { $$ = arr_empty; }
	| construct_props { $$ = $1; }
	;

construct_props:
	  construct_prop { $$ = arr_one($1); }
	| construct_props ',' construct_prop { $$ = arr_add($1, $3); }
	;

construct_prop:
	  ident '=' expr { $$ = mkProp(@$, $1, $3); }
	;

binary_expr:
	  expr PLUS expr   { $$ = mkBinaryExpr(@$, opAdd, $1, $3); }
	| expr MINUS expr  { $$ = mkBinaryExpr(@$, opSub, $1, $3); }
	| expr STAR expr   { $$ = mkBinaryExpr(@$, opMul, $1, $3); }
	| expr SLASH expr  { $$ = mkBinaryExpr(@$, opDiv, $1, $3); }
	| expr EQ expr     { $$ = mkBinaryExpr(@$, opEq, $1, $3); }
	| expr NEQ expr    { $$ = mkBinaryExpr(@$, opNeq, $1, $3); }
	| expr LEQ expr    { $$ = mkBinaryExpr(@$, opLeq, $1, $3); }
	| expr GEQ expr    { $$ = mkBinaryExpr(@$, opGeq, $1, $3); }
	| expr LT expr     { $$ = mkBinaryExpr(@$, opLt, $1, $3); }
	| expr GT expr     { $$ = mkBinaryExpr(@$, opGt, $1, $3); }
	| expr AND expr    { $$ = mkBinaryExpr(@$, opAnd, $1, $3); }
	| expr OR expr     { $$ = mkBinaryExpr(@$, opOr, $1, $3); }
	| expr AMP expr    { $$ = mkBinaryExpr(@$, opBitAnd, $1, $3); }
	| expr BAR expr    { $$ = mkBinaryExpr(@$, opBitOr, $1, $3); }
	| expr CARAT expr    { $$ = mkBinaryExpr(@$, opXor, $1, $3); }
	| expr LSHIFT expr { $$ = mkBinaryExpr(@$, opShl, $1, $3); }
	| expr RSHIFT expr { $$ = mkBinaryExpr(@$, opShr, $1, $3); }
	;

main:
	  MAIN '{' stmts '}' {
			$$ = mkFunction(
				@$,
				mkIdent(@1, strdup("main")),
				arr_empty, // args
				mkNoType(), // return type
				$3 // statements
			);
		}
	;

%%

void yyerror(Span* yylloc, yyscan_t scanner, File*, const char *s) {
	ScannerExtra extra = yyget_extra(scanner);

	if (extra.invalidChar != '\0') {
	    fprintf(
			stderr,
			"Error(%d:%d): invalid character '%c'\n",
			yylloc->begin.line,
			yylloc->begin.column,
			extra.invalidChar
		);
		return;
	}
    fprintf(
		stderr,
		"Error(%d:%d-%d:%d): %s\n",
		yylloc->begin.line,
		yylloc->begin.column,
		yylloc->end.line,
		yylloc->end.column,
		s
	);
}
