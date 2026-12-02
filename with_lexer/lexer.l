%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include "erros.h"
#include "sintatico.tab.h"

static int coluna_atual = 1; /* coluna do próximo caractere, a partir de 1 */

/* Guarda no yylloc onde o token começa (o sintático usa em @1, @2...) e avança a coluna.
   O yylineno já contou as quebras de linha do próprio token, por isso elas são descontadas. */
static void marcar_posicao(const char *texto) {
    int quebras = 0;
    yylloc.first_column = coluna_atual;
    for (const char *c = texto; *c != '\0'; c++) {
        if (*c == '\n') {
            quebras++;
            coluna_atual = 1;
        } else {
            coluna_atual++;
        }
    }
    yylloc.first_line = yylloc.last_line = yylineno - quebras;
}

static void erro_lexico(const std::string &mensagem, const char *trecho) {
    reportar_erro(Etapa::Lexica, yylloc.first_line, mensagem, trecho, yylloc.first_column);
}

#define YY_USER_ACTION marcar_posicao(yytext);
%}

%option noyywrap
%option yylineno

%%

"if"        { return T_IF; }
"else"      { return T_ELSE; }
"int"       { return T_INT; }
"return"    { return T_RETURN; }
"void"      { return T_VOID; }
"while"     { return T_WHILE; }

[a-zA-Z][a-zA-Z0-9]*  {
                        yylval.str = strdup(yytext);
                        return T_ID;
                      }

[0-9]+                {
                        yylval.num = atoi(yytext);
                        return T_NUM;
                      }

"<="        { return T_LTE; }
">="        { return T_GTE; }
"=="        { return T_EQ; }
"!="        { return T_NEQ; }

"+"|"-"|"*"|"/"|"<"|">"|"="|";"|","|"("|")"|"["|"]"|"{"|"}" {
              return yytext[0];
            }

[ \t\r\n]+  { /* Ignora espaços em branco e quebras de linha */ }

"/*"([^*]|\*+[^*/])*\*+"/" { /* Ignora comentários de bloco do C- */ }

"/*"([^*]|\*+[^*/])*\**  { /* Comentário que chega ao fim do arquivo sem fechar */
                            erro_lexico("comentário sem o */ de fechamento", "/*");
                          }

[\xC0-\xF4][\x80-\xBF]+  { /* Letra acentuada (mais de um byte em UTF-8): um erro só */
                            erro_lexico(std::string("caractere inválido '") + yytext + "'", yytext);
                          }

.           {
              erro_lexico(std::string("caractere inválido '") + yytext + "'", yytext);
            }

%%

/* Começa a ler um arquivo do início: o compilador e os testes podem ler mais de um .cm. */
void iniciar_leitura(FILE *arquivo) {
    yyrestart(arquivo);
    yylineno = 1;
    coluna_atual = 1;
    yylloc.first_line = yylloc.last_line = 1; /* um arquivo vazio não tem token para marcar a linha */
}
