#ifndef SEMANTICO_ERROS_H
#define SEMANTICO_ERROS_H

#include <ostream>
#include <string>
#include <vector>

// Módulo de erros único para todas as etapas, para as mensagens terem o mesmo formato:
//   [Semântico] linha 11: a variável 'y' não foi declarada
//       11 |     x = input(); y = input();
//          |                  ^
// Os erros não param a análise: são mostrados, guardados e resumidos no fim.
//
// O léxico e o sintático usam do mesmo jeito (detalhes em compilador/INTEGRACAO_PARSER.md):
//   reportar_erro(Etapa::Lexica, yylineno, "caractere inválido '@'", yytext);
//   reportar_erro(Etapa::Sintatica, yylineno, s, yytext);   // no yyerror(s)
// Com erro léxico ou sintático, o compilar() não roda o semântico (a árvore pode estar incompleta).

// Execucao: erros do programa já compilado, rodando no MARS (divisão por zero, índice fora do vetor).
enum class Etapa { Lexica, Sintatica, Semantica, GeracaoCodigo, Execucao };

struct Erro {
    Etapa etapa;
    int linha;             // 0 quando o erro não tem uma linha (ex.: falta a main)
    std::string mensagem;
};

// Registra um erro e mostra a mensagem na saída de erros.
// trecho: o pedaço da linha a marcar com ^^^^ (ex.: o nome não declarado); é procurado na linha.
// coluna: quem sabe a coluna (o léxico e o sintático) pode passá-la (a partir de 1) em vez de procurar.
void reportar_erro(Etapa etapa, int linha, const std::string& mensagem,
                   const std::string& trecho = "", int coluna = 0);

// Guarda o código-fonte para mostrar a linha de cada erro (false se não abrir o arquivo).
bool carregar_codigo_fonte(const std::string& caminho);
void definir_codigo_fonte(const std::string& texto);

// Texto de uma linha do código-fonte, sem o recuo ("" se não foi carregado). O gerador usa nos comentários do .asm.
std::string linha_do_codigo_fonte(int linha);

// Padrão: std::cerr. Os testes trocam a saída para conferir as mensagens.
void definir_saida_de_erros(std::ostream& saida);

// Cores nas mensagens (etapa e ^^^^ em vermelho). Automatico, o padrão, usa cores só quando os erros vão
// para um terminal e a variável de ambiente NO_COLOR não está definida.
enum class ModoDeCores { Automatico, Sempre, Nunca };
void definir_cores(ModoDeCores modo);

int quantidade_de_erros();
int quantidade_de_erros(Etapa etapa);
const std::vector<Erro>& erros_registrados();

// Apaga os erros e o código-fonte guardado (entre um programa e outro).
void limpar_erros();

// Mostra quantos erros houve, separados por etapa.
void imprimir_resumo_de_erros(std::ostream& saida);

// "Léxico", "Sintático", "Semântico", "Geração de código" ou "Execução".
std::string nome_da_etapa(Etapa etapa);

#endif // SEMANTICO_ERROS_H
