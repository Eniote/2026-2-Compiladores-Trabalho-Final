%code requires {
    #include "ast.h"
}

%{
#include <stdio.h>
#include <stdlib.h>
#include "myscanner.h"
#include "config.h"
#include "ast.h"

extern int yylex();
void yyerror(const char *s);

ASTNode *ast_root = NULL; /* Raiz da AST consumida pelo analisador semântico */
%}

/* Tipos semânticos carregados pelos tokens e não-terminais */
%union {
    ASTNode *node;
    char *str;
    int num;
    int op;
    ExpType type;
}

/* Definição dos Tokens */
%token T_IF T_ELSE T_INT T_RETURN T_VOID T_WHILE
%token <str> T_ID
%token <num> T_NUM
%token T_LTE T_GTE T_EQ T_NEQ

/* Tipagem dos Não-Terminais */
%type <node> program declaration_list declaration var_declaration fun_declaration
%type <node> params param_list param compound_stmt local_declarations statement_list
%type <node> statement expression_stmt selection_stmt iteration_stmt return_stmt
%type <node> expression var simple_expression additive_expression term factor call args arg_list
%type <type> type_specifier
%type <op> relop addop mulop

/* Resolução da ambiguidade do 'dangling-else' (else solto) */
%nonassoc LOWER_THAN_ELSE
%nonassoc T_ELSE

/* Símbolo inicial da gramática */
%start program

%%

program:
    declaration_list { ast_root = $1; $$ = $1; }
    ;

declaration_list:
    declaration_list declaration { $$ = appendSibling($1, $2); }
    | declaration                { $$ = $1; }
    ;

declaration:
    var_declaration   { $$ = $1; }
    | fun_declaration { $$ = $1; }
    ;

var_declaration:
    type_specifier T_ID ';' {
        $$ = newDeclNode(VAR_DECL_K);
        $$->type = $1;
        $$->name = $2;
    }
    | type_specifier T_ID '[' T_NUM ']' ';' {
        $$ = newDeclNode(ARRAY_DECL_K);
        $$->type = $1;
        $$->name = $2;
        $$->val = $4;
    }
    ;

type_specifier:
    T_INT    { $$ = INT_TYPE; }
    | T_VOID { $$ = VOID_TYPE; }
    ;

fun_declaration:
    type_specifier T_ID '(' params ')' compound_stmt {
        $$ = newDeclNode(FUN_DECL_K);
        $$->type = $1;
        $$->name = $2;
        $$->child[0] = $4;
        $$->child[1] = $6;
    }
    ;

params:
    param_list { $$ = $1; }
    | T_VOID   { $$ = NULL; }
    ;

param_list:
    param_list ',' param { $$ = appendSibling($1, $3); }
    | param              { $$ = $1; }
    ;

param:
    type_specifier T_ID {
        $$ = newDeclNode(PARAM_K);
        $$->type = $1;
        $$->name = $2;
    }
    | type_specifier T_ID '[' ']' {
        $$ = newDeclNode(ARRAY_PARAM_K);
        $$->type = $1;
        $$->name = $2;
    }
    ;

compound_stmt:
    '{' local_declarations statement_list '}' {
        $$ = newStmtNode(COMPOUND_K);
        $$->child[0] = $2;
        $$->child[1] = $3;
    }
    ;

local_declarations:
    local_declarations var_declaration { $$ = appendSibling($1, $2); }
    | /* vazio */                      { $$ = NULL; }
    ;

statement_list:
    statement_list statement { $$ = appendSibling($1, $2); }
    | /* vazio */            { $$ = NULL; }
    ;

statement:
    expression_stmt  { $$ = $1; }
    | compound_stmt  { $$ = $1; }
    | selection_stmt { $$ = $1; }
    | iteration_stmt { $$ = $1; }
    | return_stmt    { $$ = $1; }
    ;

expression_stmt:
    expression ';' { $$ = $1; }
    | ';'          { $$ = NULL; }
    ;

selection_stmt:
    T_IF '(' expression ')' statement %prec LOWER_THAN_ELSE {
        $$ = newStmtNode(IF_K);
        $$->child[0] = $3;
        $$->child[1] = $5;
    }
    | T_IF '(' expression ')' statement T_ELSE statement {
        $$ = newStmtNode(IF_K);
        $$->child[0] = $3;
        $$->child[1] = $5;
        $$->child[2] = $7;
    }
    ;

iteration_stmt:
    T_WHILE '(' expression ')' statement {
        $$ = newStmtNode(WHILE_K);
        $$->child[0] = $3;
        $$->child[1] = $5;
    }
    ;

return_stmt:
    T_RETURN ';' {
        $$ = newStmtNode(RETURN_K);
    }
    | T_RETURN expression ';' {
        $$ = newStmtNode(RETURN_K);
        $$->child[0] = $2;
    }
    ;

expression:
    var '=' expression {
        $$ = newExpNode(ASSIGN_K);
        $$->child[0] = $1;
        $$->child[1] = $3;
    }
    | simple_expression { $$ = $1; }
    ;

var:
    T_ID {
        $$ = newExpNode(ID_K);
        $$->name = $1;
    }
    | T_ID '[' expression ']' {
        $$ = newExpNode(ARRAY_ACCESS_K);
        $$->name = $1;
        $$->child[0] = $3;
    }
    ;

simple_expression:
    additive_expression relop additive_expression {
        $$ = newExpNode(OP_K);
        $$->op = $2;
        $$->child[0] = $1;
        $$->child[1] = $3;
    }
    | additive_expression { $$ = $1; }
    ;

relop:
    T_LTE   { $$ = T_LTE; }
    | '<'   { $$ = '<'; }
    | '>'   { $$ = '>'; }
    | T_GTE { $$ = T_GTE; }
    | T_EQ  { $$ = T_EQ; }
    | T_NEQ { $$ = T_NEQ; }
    ;

additive_expression:
    additive_expression addop term {
        $$ = newExpNode(OP_K);
        $$->op = $2;
        $$->child[0] = $1;
        $$->child[1] = $3;
    }
    | term { $$ = $1; }
    ;

addop:
    '+'   { $$ = '+'; }
    | '-' { $$ = '-'; }
    ;

term:
    term mulop factor {
        $$ = newExpNode(OP_K);
        $$->op = $2;
        $$->child[0] = $1;
        $$->child[1] = $3;
    }
    | factor { $$ = $1; }
    ;

mulop:
    '*'   { $$ = '*'; }
    | '/' { $$ = '/'; }
    ;

factor:
    '(' expression ')' { $$ = $2; }
    | var              { $$ = $1; }
    | call             { $$ = $1; }
    | T_NUM {
        $$ = newExpNode(CONST_K);
        $$->val = $1;
    }
    ;

call:
    T_ID '(' args ')' {
        $$ = newExpNode(CALL_K);
        $$->name = $1;
        $$->child[0] = $3;
    }
    ;

args:
    arg_list      { $$ = $1; }
    | /* vazio */ { $$ = NULL; }
    ;

arg_list:
    arg_list ',' expression { $$ = appendSibling($1, $3); }
    | expression            { $$ = $1; }
    ;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Erro sintático: %s\n", s);
}

int main(void) {
    printf("Digite o código em C- (Ctrl+D no Linux / Ctrl+Z no Windows para finalizar):\n");
    if (yyparse() == 0) {
        printf("\nÁrvore Sintática Abstrata (AST) gerada:\n\n");
        printAST(ast_root, 0);
    }
    return 0;
}
