%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sintatico.tab.h"

/* Antes de cada token: guarda a linha dele no yylloc, que o sintático usa em @1, @2... */
#define YY_USER_ACTION yylloc.first_line = yylloc.last_line = yylineno;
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

.           {
              fprintf(stderr, "Erro léxico na linha %d: caractere inválido '%s'\n", yylineno, yytext);
            }

%%

/* Começa a ler um arquivo do início: o compilador e os testes podem ler mais de um .cm. */
void iniciar_leitura(FILE *arquivo) {
    yyrestart(arquivo);
    yylineno = 1;
}
