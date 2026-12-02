%code requires {
    #include "arvore.h"
}

%{
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include "sintatico.h"

extern int yylex();
void yyerror(const char *s);
void iniciar_leitura(FILE *arquivo); /* definida no lexer.l */

NoArvore *raiz_da_arvore = NULL; /* Raiz da árvore consumida pelo analisador semântico */

/* O léxico copia o texto do ID com strdup; o nó guarda o nome numa std::string. */
static std::string tomar_nome(char *texto) {
    std::string nome = texto;
    free(texto);
    return nome;
}
%}

/* Posição de cada símbolo em @1, @2...: a linha de cada nó vem daqui (o léxico preenche o yylloc) */
%locations

/* Tipos semânticos carregados pelos tokens e não-terminais */
%union {
    NoArvore *node;
    char *str;
    int num;
    Operador op;
    TipoDado type;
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
    declaration_list { raiz_da_arvore = $1; $$ = $1; }
    ;

declaration_list:
    declaration_list declaration { $$ = adicionar_irmao($1, $2); }
    | declaration                { $$ = $1; }
    ;

declaration:
    var_declaration   { $$ = $1; }
    | fun_declaration { $$ = $1; }
    ;

var_declaration:
    type_specifier T_ID ';' {
        $$ = novo_no_declaracao(TipoDeclaracao::Variavel, @2.first_line);
        $$->tipo_declarado = $1;
        $$->nome = tomar_nome($2);
    }
    | type_specifier T_ID '[' T_NUM ']' ';' {
        $$ = novo_no_declaracao(TipoDeclaracao::Vetor, @2.first_line);
        $$->tipo_declarado = $1;
        $$->nome = tomar_nome($2);
        $$->valor = $4;
    }
    ;

type_specifier:
    T_INT    { $$ = TipoDado::Inteiro; }
    | T_VOID { $$ = TipoDado::Void; }
    ;

fun_declaration:
    type_specifier T_ID '(' params ')' compound_stmt {
        $$ = novo_no_declaracao(TipoDeclaracao::Funcao, @2.first_line);
        $$->tipo_declarado = $1;
        $$->nome = tomar_nome($2);
        $$->filho[0] = $4;
        $$->filho[1] = $6;
    }
    ;

params:
    param_list { $$ = $1; }
    | T_VOID   { $$ = NULL; }
    ;

param_list:
    param_list ',' param { $$ = adicionar_irmao($1, $3); }
    | param              { $$ = $1; }
    ;

param:
    type_specifier T_ID {
        $$ = novo_no_declaracao(TipoDeclaracao::Parametro, @2.first_line);
        $$->tipo_declarado = $1;
        $$->nome = tomar_nome($2);
    }
    | type_specifier T_ID '[' ']' {
        $$ = novo_no_declaracao(TipoDeclaracao::ParametroVetor, @2.first_line);
        $$->tipo_declarado = $1;
        $$->nome = tomar_nome($2);
    }
    ;

compound_stmt:
    '{' local_declarations statement_list '}' {
        $$ = novo_no_comando(TipoComando::Composto, @1.first_line);
        $$->filho[0] = $2;
        $$->filho[1] = $3;
    }
    ;

local_declarations:
    local_declarations var_declaration { $$ = adicionar_irmao($1, $2); }
    | /* vazio */                      { $$ = NULL; }
    ;

statement_list:
    statement_list statement { $$ = adicionar_irmao($1, $2); }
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
        $$ = novo_no_comando(TipoComando::Se, @1.first_line);
        $$->filho[0] = $3;
        $$->filho[1] = $5;
    }
    | T_IF '(' expression ')' statement T_ELSE statement {
        $$ = novo_no_comando(TipoComando::Se, @1.first_line);
        $$->filho[0] = $3;
        $$->filho[1] = $5;
        $$->filho[2] = $7;
    }
    ;

iteration_stmt:
    T_WHILE '(' expression ')' statement {
        $$ = novo_no_comando(TipoComando::Enquanto, @1.first_line);
        $$->filho[0] = $3;
        $$->filho[1] = $5;
    }
    ;

return_stmt:
    T_RETURN ';' {
        $$ = novo_no_comando(TipoComando::Retorno, @1.first_line);
    }
    | T_RETURN expression ';' {
        $$ = novo_no_comando(TipoComando::Retorno, @1.first_line);
        $$->filho[0] = $2;
    }
    ;

expression:
    var '=' expression {
        $$ = novo_no_expressao(TipoExpressao::Atribuicao, @1.first_line);
        $$->filho[0] = $1;
        $$->filho[1] = $3;
    }
    | simple_expression { $$ = $1; }
    ;

var:
    T_ID {
        $$ = novo_no_expressao(TipoExpressao::Variavel, @1.first_line);
        $$->nome = tomar_nome($1);
    }
    | T_ID '[' expression ']' {
        $$ = novo_no_expressao(TipoExpressao::VetorIndexado, @1.first_line);
        $$->nome = tomar_nome($1);
        $$->filho[0] = $3;
    }
    ;

simple_expression:
    additive_expression relop additive_expression {
        $$ = novo_no_expressao(TipoExpressao::Operacao, @2.first_line);
        $$->operador = $2;
        $$->filho[0] = $1;
        $$->filho[1] = $3;
    }
    | additive_expression { $$ = $1; }
    ;

relop:
    T_LTE   { $$ = Operador::MenorIgual; }
    | '<'   { $$ = Operador::Menor; }
    | '>'   { $$ = Operador::Maior; }
    | T_GTE { $$ = Operador::MaiorIgual; }
    | T_EQ  { $$ = Operador::Igual; }
    | T_NEQ { $$ = Operador::Diferente; }
    ;

additive_expression:
    additive_expression addop term {
        $$ = novo_no_expressao(TipoExpressao::Operacao, @2.first_line);
        $$->operador = $2;
        $$->filho[0] = $1;
        $$->filho[1] = $3;
    }
    | term { $$ = $1; }
    ;

addop:
    '+'   { $$ = Operador::Soma; }
    | '-' { $$ = Operador::Subtracao; }
    ;

term:
    term mulop factor {
        $$ = novo_no_expressao(TipoExpressao::Operacao, @2.first_line);
        $$->operador = $2;
        $$->filho[0] = $1;
        $$->filho[1] = $3;
    }
    | factor { $$ = $1; }
    ;

mulop:
    '*'   { $$ = Operador::Multiplicacao; }
    | '/' { $$ = Operador::Divisao; }
    ;

factor:
    '(' expression ')' { $$ = $2; }
    | var              { $$ = $1; }
    | call             { $$ = $1; }
    | T_NUM {
        $$ = novo_no_expressao(TipoExpressao::Constante, @1.first_line);
        $$->valor = $1;
    }
    ;

call:
    T_ID '(' args ')' {
        $$ = novo_no_expressao(TipoExpressao::Chamada, @1.first_line);
        $$->nome = tomar_nome($1);
        $$->filho[0] = $3;
    }
    ;

args:
    arg_list      { $$ = $1; }
    | /* vazio */ { $$ = NULL; }
    ;

arg_list:
    arg_list ',' expression { $$ = adicionar_irmao($1, $3); }
    | expression            { $$ = $1; }
    ;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Erro sintático: %s\n", s);
}

NoArvore *analisar_sintaticamente(FILE *arquivo) {
    iniciar_leitura(arquivo);
    raiz_da_arvore = NULL;
    if (yyparse() != 0) return NULL;
    return raiz_da_arvore;
}
