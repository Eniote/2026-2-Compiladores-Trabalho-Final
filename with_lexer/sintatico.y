%code requires {
    #include "arvore.h"
}

%{
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include "erros.h"
#include "sintatico.h"

extern int yylex();
extern char *yytext;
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

/* As mensagens de erro de sintaxe são montadas em yyreport_syntax_error, em português */
%define parse.error custom

/* Tipos semânticos carregados pelos tokens e não-terminais */
%union {
    NoArvore *node;
    char *str;
    int num;
    Operador op;
    TipoDado type;
}

/* Definição dos Tokens (entre aspas, como aparecem nas mensagens de erro) */
%token T_IF "if" T_ELSE "else" T_INT "int" T_RETURN "return" T_VOID "void" T_WHILE "while"
%token <str> T_ID
%token <num> T_NUM
%token T_LTE "<=" T_GTE ">=" T_EQ "==" T_NEQ "!="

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
    reportar_erro(Etapa::Sintatica, yylloc.first_line, s);
}

/* Como o token aparece na mensagem: 'if', ';', identificador... */
static std::string nome_do_token(yysymbol_kind_t token) {
    if (token == YYSYMBOL_T_ID) return "identificador";
    if (token == YYSYMBOL_T_NUM) return "número";
    std::string nome = yysymbol_name(token); /* if ou ';' */
    if (nome.front() == '\'') nome = nome.substr(1, nome.size() - 2);
    return "'" + nome + "'";
}

/* Erro de sintaxe: diz o que era esperado e marca o token encontrado no lugar, por exemplo
     [Sintático] linha 6: era esperado ';' antes de 'else'
   Quando muita coisa caberia ali, diz só que o token não era esperado. */
static int yyreport_syntax_error(const yypcontext_t *contexto) {
    const yysymbol_kind_t encontrado = yypcontext_token(contexto);
    const YYLTYPE *posicao = yypcontext_location(contexto);
    const bool fim_do_arquivo = encontrado == YYSYMBOL_YYEOF;
    const std::string texto = fim_do_arquivo ? "" : yytext;

    yysymbol_kind_t esperados[4];
    const int quantos = yypcontext_expected_tokens(contexto, esperados, 4);

    std::string mensagem;
    if (quantos > 0) {
        mensagem = "era esperado ";
        for (int i = 0; i < quantos; i++) {
            if (i > 0) mensagem += (i == quantos - 1) ? " ou " : ", ";
            mensagem += nome_do_token(esperados[i]);
        }
        mensagem += fim_do_arquivo ? " antes do fim do arquivo" : " antes de '" + texto + "'";
    } else {
        mensagem = fim_do_arquivo ? "o arquivo terminou antes do fim do programa"
                                  : "'" + texto + "' não era esperado aqui";
    }
    reportar_erro(Etapa::Sintatica, posicao->first_line, mensagem, texto, fim_do_arquivo ? 0 : posicao->first_column);
    return 0;
}

NoArvore *analisar_sintaticamente(FILE *arquivo) {
    iniciar_leitura(arquivo);
    raiz_da_arvore = NULL;
    if (yyparse() != 0) return NULL;
    return raiz_da_arvore;
}
