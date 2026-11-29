#ifndef SEMANTICO_ERROS_H
#define SEMANTICO_ERROS_H

#include <ostream>
#include <string>
#include <vector>

// Módulo de tratamento de erros do compilador.
//
// É um módulo único para todas as etapas (léxico, sintático, semântico e
// geração de código), para que todas as mensagens tenham o mesmo formato:
//
//   [Semântico] linha 11: variável 'x' não foi declarada
//      11 |     x = input(); y = input();
//
// A segunda linha (o trecho do código) só aparece se o código-fonte foi
// carregado com carregar_codigo_fonte() ou definir_codigo_fonte().
//
// Os erros não interrompem a análise: cada um é mostrado na hora e guardado,
// e no fim o resumo diz quantos houve. Quem chama decide se pode seguir para
// a próxima etapa (por exemplo, não gerar código se houve erro semântico).

enum class Etapa { Lexica, Sintatica, Semantica, GeracaoCodigo };

struct Erro {
    Etapa etapa;
    int linha;             // 0 quando o erro não tem uma linha (ex.: falta a main)
    std::string mensagem;
};

// Registra um erro e mostra a mensagem na saída de erros.
void reportar_erro(Etapa etapa, int linha, const std::string& mensagem);

// Guarda as linhas do código-fonte para mostrar o trecho de cada erro.
// Devolve false se o arquivo não pôde ser aberto.
bool carregar_codigo_fonte(const std::string& caminho);
void definir_codigo_fonte(const std::string& texto);

// Por padrão os erros vão para std::cerr. Os testes trocam a saída para
// conferir as mensagens.
void definir_saida_de_erros(std::ostream& saida);

int quantidade_de_erros();
int quantidade_de_erros(Etapa etapa);
const std::vector<Erro>& erros_registrados();

// Apaga os erros registrados e o código-fonte guardado (usado entre um
// programa e outro nos testes).
void limpar_erros();

// Mostra quantos erros houve, separados por etapa.
void imprimir_resumo_de_erros(std::ostream& saida);

// "Léxico", "Sintático", "Semântico" ou "Geração de código".
std::string nome_da_etapa(Etapa etapa);

#endif // SEMANTICO_ERROS_H
