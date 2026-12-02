#ifndef SEMANTICO_ERROS_H
#define SEMANTICO_ERROS_H

#include <ostream>
#include <string>
#include <vector>

// Módulo de erros de todas as etapas: mostra, guarda e resume no fim (a análise não para no erro).
//   [Semântico] linha 11: a variável 'y' não foi declarada
//       11 |     x = input(); y = input();
//          |                  ^
// No léxico e no sintático: reportar_erro(Etapa::Sintatica, yylineno, s, yytext) (ver INTEGRACAO_PARSER.md).

// Execucao: erros do programa rodando no MARS.
enum class Etapa { Lexica, Sintatica, Semantica, GeracaoCodigo, Execucao };

struct Erro {
    Etapa etapa;
    int linha;             // 0 quando o erro não tem uma linha (ex.: falta a main)
    std::string mensagem;
};

// Registra e mostra um erro. O ^^^^ vai sob o trecho (procurado na linha) ou na coluna, se passada (a partir de 1).
void reportar_erro(Etapa etapa, int linha, const std::string& mensagem,
                   const std::string& trecho = "", int coluna = 0);

// Guarda o código-fonte para mostrar a linha de cada erro (false se não abrir o arquivo).
bool carregar_codigo_fonte(const std::string& caminho);
void definir_codigo_fonte(const std::string& texto);

// Linha do código-fonte sem o recuo ("" se não carregado); o gerador usa nos comentários do .asm.
std::string linha_do_codigo_fonte(int linha);

// Padrão: std::cerr. Os testes trocam a saída para conferir as mensagens.
void definir_saida_de_erros(std::ostream& saida);

// Cores (etapa e ^^^^ em vermelho). Automatico: só num terminal e sem a variável NO_COLOR.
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
