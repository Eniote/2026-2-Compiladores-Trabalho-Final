// Testes do gerador: cada caso gera o .asm de um programa (árvore montada à mão) e roda no MARS
// com entradas fixas, comparando a saída e o código de saída com os esperados.
// Uso: testes_gerador [--saidas]

#include <algorithm>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "compilador.h"
#include "erros.h"
#include "exemplos.h"
#include "gerador_mips.h"
#include "mars.h"
#include "montar_arvore.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

constexpr TipoDado TIPO_INT = TipoDado::Inteiro;
constexpr TipoDado TIPO_VOID = TipoDado::Void;
using enum Operador;

struct Execucao {
    std::string entrada;          // o que o programa lê com input(), um número por linha
    std::string saida_esperada;   // o que o programa escreve com output()
    int codigo_esperado = 0;      // 1 quando o programa deve parar com erro em tempo de execução
};

struct CasoDeTeste {
    std::string nome;
    std::string arquivo;          // .cm em gerador/testes, ou o nome de um exemplo do semântico
    std::function<NoArvore*()> montar_arvore;
    std::vector<Execucao> execucoes;
};

// ---- Ajudantes para montar as árvores ----

NoArvore* escreve(NoArvore* valor, int linha) { return chamada("output", valor, linha); }
NoArvore* le(int linha) { return chamada("input", nullptr, linha); }
NoArvore* num(int valor, int linha) { return constante(valor, linha); }
NoArvore* incrementa(const std::string& nome, int linha) {
    return atribuicao(variavel(nome, linha), operacao(Soma, variavel(nome, linha), num(1, linha), linha), linha);
}

// ---- Programas de teste ----

NoArvore* arvore_precedencia() {
    return declaracao_funcao(TIPO_VOID, "main", nullptr,
        bloco(lista({declaracao_variavel(TIPO_INT, "x", 2), declaracao_variavel(TIPO_INT, "y", 2)}),
              lista({atribuicao(variavel("x", 3), le(3), 3),
                     escreve(operacao(Soma, num(2, 4), operacao(Multiplicacao, num(3, 4), num(4, 4), 4), 4), 4),
                     escreve(operacao(Multiplicacao, operacao(Soma, num(2, 5), num(3, 5), 5), num(4, 5), 5), 5),
                     escreve(operacao(Subtracao, operacao(Subtracao, num(10, 6), num(4, 6), 6), num(3, 6), 6), 6),
                     escreve(operacao(Divisao, num(20, 7), num(3, 7), 7), 7),
                     escreve(operacao(Soma,
                                      operacao(Subtracao, num(7, 8), operacao(Multiplicacao, num(2, 8), num(3, 8), 8), 8),
                                      operacao(Divisao, num(8, 8), num(4, 8), 8), 8), 8),
                     escreve(operacao(Subtracao, num(0, 9), variavel("x", 9), 9), 9),
                     escreve(operacao(Menor, num(3, 10), num(5, 10), 10), 10),
                     escreve(operacao(MenorIgual, num(5, 11), num(4, 11), 11), 11),
                     escreve(operacao(Maior, variavel("x", 12), num(4, 12), 12), 12),
                     escreve(operacao(MaiorIgual, variavel("x", 13), num(6, 13), 13), 13),
                     escreve(operacao(Igual, operacao(Soma, num(2, 14), num(3, 14), 14), variavel("x", 14), 14), 14),
                     escreve(operacao(Diferente, variavel("x", 15), num(5, 15), 15), 15),
                     atribuicao(variavel("x", 16),
                                atribuicao(variavel("y", 16), operacao(Multiplicacao, variavel("x", 16), num(2, 16), 16), 16), 16),
                     escreve(operacao(Soma, variavel("x", 17), variavel("y", 17), 17), 17)}), 1), 1);
}

NoArvore* arvore_tabuada() {
    return declaracao_funcao(TIPO_VOID, "main", nullptr,
        bloco(lista({declaracao_variavel(TIPO_INT, "i", 2), declaracao_variavel(TIPO_INT, "j", 2),
                     declaracao_variavel(TIPO_INT, "n", 2)}),
              lista({atribuicao(variavel("n", 3), le(3), 3),
                     atribuicao(variavel("i", 4), num(1, 4), 4),
                     enquanto(operacao(MenorIgual, variavel("i", 5), variavel("n", 5), 5),
                         bloco(nullptr, lista({
                             atribuicao(variavel("j", 6), num(1, 6), 6),
                             enquanto(operacao(MenorIgual, variavel("j", 7), variavel("n", 7), 7),
                                 bloco(nullptr, lista({
                                     escreve(operacao(Multiplicacao, variavel("i", 8), variavel("j", 8), 8), 8),
                                     incrementa("j", 9)}), 7), 7),
                             incrementa("i", 11)}), 5), 5),
                     se(operacao(Maior, variavel("n", 13), num(2, 13), 13), escreve(num(1, 13), 13), escreve(num(0, 13), 13), 13),
                     se(operacao(Igual, variavel("n", 14), num(3, 14), 14),
                        bloco(declaracao_variavel(TIPO_INT, "k", 15),
                              lista({atribuicao(variavel("k", 16), operacao(Multiplicacao, variavel("n", 16), num(100, 16), 16), 16),
                                     escreve(variavel("k", 17), 17)}), 14), nullptr, 14)}), 1), 1);
}

NoArvore* arvore_funcoes() {
    return lista({
        declaracao_funcao(TIPO_INT, "fatorial", parametro(TIPO_INT, "n", 1),
            bloco(nullptr, lista({
                se(operacao(MenorIgual, variavel("n", 2), num(1, 2), 2), retorno(num(1, 2), 2), nullptr, 2),
                retorno(operacao(Multiplicacao, variavel("n", 3),
                                 chamada("fatorial", operacao(Subtracao, variavel("n", 3), num(1, 3), 3), 3), 3), 3)}), 1), 1),
        declaracao_funcao(TIPO_INT, "sub", lista({parametro(TIPO_INT, "a", 5), parametro(TIPO_INT, "b", 5)}),
            bloco(nullptr, retorno(operacao(Subtracao, variavel("a", 6), variavel("b", 6), 6), 6), 5), 5),
        declaracao_funcao(TIPO_VOID, "mostra", parametro(TIPO_INT, "x", 8),
            bloco(nullptr, lista({escreve(variavel("x", 9), 9), retorno(nullptr, 10)}), 8), 8),
        declaracao_funcao(TIPO_VOID, "main", nullptr,
            bloco(declaracao_variavel(TIPO_INT, "n", 13),
                  lista({atribuicao(variavel("n", 14), le(14), 14),
                         escreve(chamada("fatorial", variavel("n", 15), 15), 15),
                         escreve(chamada("sub", lista({le(16), le(16)}), 16), 16),
                         chamada("mostra", operacao(Soma, num(1, 17),
                             chamada("sub", lista({num(10, 17), chamada("fatorial", num(3, 17), 17)}), 17), 17), 17)}), 12), 12)});
}

NoArvore* arvore_vetores() {
    return lista({
        declaracao_funcao(TIPO_VOID, "dobra", lista({parametro_vetor(TIPO_INT, "a", 1), parametro(TIPO_INT, "n", 1)}),
            bloco(declaracao_variavel(TIPO_INT, "i", 2), lista({
                atribuicao(variavel("i", 3), num(0, 3), 3),
                enquanto(operacao(Menor, variavel("i", 4), variavel("n", 4), 4),
                    bloco(nullptr, lista({
                        atribuicao(indexado("a", variavel("i", 5), 5),
                                   operacao(Multiplicacao, indexado("a", variavel("i", 5), 5), num(2, 5), 5), 5),
                        incrementa("i", 6)}), 4), 4)}), 1), 1),
        declaracao_funcao(TIPO_INT, "soma", lista({parametro_vetor(TIPO_INT, "a", 9), parametro(TIPO_INT, "n", 9)}),
            bloco(lista({declaracao_variavel(TIPO_INT, "i", 10), declaracao_variavel(TIPO_INT, "total", 10)}), lista({
                atribuicao(variavel("i", 11), num(0, 11), 11),
                atribuicao(variavel("total", 11), num(0, 11), 11),
                enquanto(operacao(Menor, variavel("i", 12), variavel("n", 12), 12),
                    bloco(nullptr, lista({
                        atribuicao(variavel("total", 13),
                                   operacao(Soma, variavel("total", 13), indexado("a", variavel("i", 13), 13), 13), 13),
                        incrementa("i", 14)}), 12), 12),
                retorno(variavel("total", 16), 16)}), 9), 9),
        declaracao_vetor(TIPO_INT, "g", 3, 18),
        declaracao_funcao(TIPO_VOID, "main", nullptr,
            bloco(lista({declaracao_vetor(TIPO_INT, "v", 5, 20), declaracao_variavel(TIPO_INT, "i", 20)}), lista({
                atribuicao(variavel("i", 21), num(0, 21), 21),
                enquanto(operacao(Menor, variavel("i", 22), num(5, 22), 22),
                    bloco(nullptr, lista({
                        atribuicao(indexado("v", variavel("i", 23), 23), le(23), 23),
                        incrementa("i", 24)}), 22), 22),
                chamada("dobra", lista({variavel("v", 26), num(5, 26)}), 26),
                atribuicao(variavel("i", 27), num(0, 27), 27),
                enquanto(operacao(Menor, variavel("i", 28), num(5, 28), 28),
                    bloco(nullptr, lista({
                        escreve(indexado("v", variavel("i", 29), 29), 29),
                        incrementa("i", 30)}), 28), 28),
                escreve(chamada("soma", lista({variavel("v", 32), num(5, 32)}), 32), 32),
                atribuicao(indexado("g", num(0, 33), 33), num(7, 33), 33),
                atribuicao(indexado("g", num(1, 33), 33), num(8, 33), 33),
                atribuicao(indexado("g", num(2, 33), 33),
                           operacao(Soma, indexado("g", num(0, 33), 33), indexado("g", num(1, 33), 33), 33), 33),
                chamada("dobra", lista({variavel("g", 34), num(3, 34)}), 34),
                escreve(chamada("soma", lista({variavel("g", 35), num(3, 35)}), 35), 35)}), 19), 19)});
}

NoArvore* arvore_divisao_por_zero() {
    return declaracao_funcao(TIPO_VOID, "main", nullptr,
        bloco(declaracao_variavel(TIPO_INT, "x", 2),
              lista({atribuicao(variavel("x", 3), le(3), 3),
                     escreve(operacao(Divisao, num(100, 4), variavel("x", 4), 4), 4),
                     escreve(num(1, 5), 5)}), 1), 1);
}

NoArvore* arvore_indice_fora_do_vetor() {
    return lista({
        declaracao_vetor(TIPO_INT, "g", 3, 1),
        declaracao_funcao(TIPO_VOID, "main", nullptr,
            bloco(lista({declaracao_vetor(TIPO_INT, "v", 4, 3), declaracao_variavel(TIPO_INT, "i", 3)}),
                  lista({atribuicao(variavel("i", 4), le(4), 4),
                         atribuicao(indexado("v", variavel("i", 5), 5), num(10, 5), 5),
                         escreve(indexado("v", variavel("i", 6), 6), 6),
                         atribuicao(indexado("g", operacao(Subtracao, variavel("i", 7), num(1, 7), 7), 7), num(5, 7), 7),
                         escreve(indexado("g", operacao(Subtracao, variavel("i", 8), num(1, 8), 8), 8), 8)}), 2), 2)});
}

std::vector<CasoDeTeste> montar_casos() {
    return {
        {"gcd do apêndice A", "gcd", buscar_exemplo("gcd")->montar_arvore,
         {{"36\n24\n", "12"}, {"17\n5\n", "1"}, {"100\n75\n", "25"}}},
        {"ordenação do apêndice A", "ordenacao", buscar_exemplo("ordenacao")->montar_arvore,
         {{"5\n3\n9\n1\n7\n2\n8\n6\n4\n0\n", "0\n1\n2\n3\n4\n5\n6\n7\n8\n9"},
          {"10\n-3\n7\n7\n0\n100\n-50\n2\n1\n9\n", "-50\n-3\n0\n1\n2\n7\n7\n9\n10\n100"}}},
        {"precedência e comparações", "precedencia.cm", arvore_precedencia,
         {{"5\n", "14\n20\n3\n6\n3\n-5\n1\n0\n1\n0\n1\n0\n20"}}},
        {"while aninhado, if/else e bloco", "tabuada.cm", arvore_tabuada,
         {{"3\n", "1\n2\n3\n2\n4\n6\n3\n6\n9\n1\n300"}, {"2\n", "1\n2\n2\n4\n0"}}},
        {"recursão e argumentos", "funcoes.cm", arvore_funcoes,
         {{"5\n9\n4\n", "120\n5\n5"}, {"0\n3\n10\n", "1\n-7\n5"}}},
        {"vetor local e por referência", "vetores.cm", arvore_vetores,
         {{"1\n2\n3\n4\n5\n", "2\n4\n6\n8\n10\n30\n60"}}},
        {"divisão por zero", "divisao_por_zero.cm", arvore_divisao_por_zero,
         {{"4\n", "25\n1"},
          {"0\n", "Erro na linha 4: tentativa de dividir por zero", 1}}},
        {"índice fora do vetor", "indice_fora_do_vetor.cm", arvore_indice_fora_do_vetor,
         {{"2\n", "10\n5"},
          {"4\n", "Erro na linha 5: acesso a v[4], fora dos limites do vetor (de 0 a 3)", 1},
          {"0\n", "10\nErro na linha 7: acesso a g[-1], fora dos limites do vetor (de 0 a 2)", 1}}},
    };
}

// ---- Execução ----

using Falhas = std::vector<std::string>;

std::string ler_arquivo(const std::string& caminho) {
    std::ifstream arquivo(caminho);
    std::stringstream conteudo;
    conteudo << arquivo.rdbuf();
    return conteudo.str();
}

// Tira os \r do Windows e as quebras de linha do fim, que o MARS acrescenta ao terminar.
std::string normalizar(std::string texto) {
    std::erase(texto, '\r');
    while (!texto.empty() && (texto.back() == '\n' || texto.back() == ' ')) texto.pop_back();
    return texto;
}

std::string em_uma_linha(const std::string& texto) {
    std::string resultado = texto;
    std::ranges::replace(resultado, '\n', ' ');
    return resultado;
}

// O código-fonte serve só para os comentários "# linha N" do .asm.
void carregar_fonte(const CasoDeTeste& caso, Falhas& falhas) {
    if (const ProgramaDeExemplo* exemplo = buscar_exemplo(caso.arquivo)) {
        definir_codigo_fonte(exemplo->codigo_fonte);
        return;
    }
    const std::string caminho = std::string(PASTA_DOS_TESTES) + "/" + caso.arquivo;
    if (!carregar_codigo_fonte(caminho)) falhas.push_back("não foi possível abrir " + caminho);
}

bool executar_caso(const CasoDeTeste& caso, bool usar_mars, bool mostrar_saidas) {
    Falhas falhas;
    limpar_erros();
    carregar_fonte(caso, falhas);

    NoArvore* raiz = caso.montar_arvore();
    TabelaSimbolos tabela;
    std::ostringstream relatorio;
    const std::string base = std::string(PASTA_TEMPORARIA) + "/" + std::filesystem::path(caso.arquivo).stem().string();
    const std::string caminho_asm = base + ".asm";

    if (!compilar(raiz, tabela, OpcoesDoCompilador{}, relatorio)) {
        falhas.push_back("o semântico encontrou erros:\n" + relatorio.str());
    } else if (!gerar_codigo(raiz, caminho_asm)) {
        falhas.push_back("não foi possível gravar " + caminho_asm);
    } else if (usar_mars) {
        for (size_t i = 0; i < caso.execucoes.size(); i++) {
            const Execucao& execucao = caso.execucoes[i];
            const std::string entrada = base + "_entrada.txt";
            const std::string saida = base + "_saida.txt";
            std::ofstream(entrada) << execucao.entrada;

            const int codigo = executar_no_mars(caminho_asm, entrada, saida);
            const std::string obtida = normalizar(ler_arquivo(saida));
            if (obtida != execucao.saida_esperada || codigo != execucao.codigo_esperado) {
                falhas.push_back(std::format("execução {} (entrada: {}): esperava \"{}\" (código {}), veio \"{}\" (código {})",
                                             i + 1, em_uma_linha(normalizar(execucao.entrada)),
                                             em_uma_linha(execucao.saida_esperada), execucao.codigo_esperado,
                                             em_uma_linha(obtida), codigo));
            } else if (mostrar_saidas) {
                std::cout << "          entrada: " << em_uma_linha(normalizar(execucao.entrada))
                          << "  ->  saída: " << em_uma_linha(obtida) << "\n";
            }
        }
    }
    liberar_arvore(raiz);

    const bool passou = falhas.empty();
    std::cout << (passou ? "[OK]      " : "[FALHOU]  ") << caso.nome << "  (" << caso.arquivo << ", "
              << (usar_mars ? std::to_string(caso.execucoes.size()) + " execução(ões) no MARS" : "só a geração")
              << ")\n";
    for (const std::string& falha : falhas) {
        std::cout << "          - " << falha << "\n";
    }
    return passou;
}

// O erro da etapa de geração de código: arquivo de saída que não pode ser criado.
bool testar_erro_de_gravacao() {
    limpar_erros();
    std::ostringstream mensagens;
    definir_saida_de_erros(mensagens);
    NoArvore* raiz = arvore_divisao_por_zero();
    TabelaSimbolos tabela;
    std::ostringstream relatorio;
    compilar(raiz, tabela, OpcoesDoCompilador{}, relatorio);
    const bool gravou = gerar_codigo(raiz, std::string(PASTA_TEMPORARIA) + "/pasta_que_nao_existe/x.asm");
    liberar_arvore(raiz);
    definir_saida_de_erros(std::cerr);

    const bool passou = !gravou && quantidade_de_erros(Etapa::GeracaoCodigo) == 1 &&
                        mensagens.str().find("[Geração de código]") != std::string::npos;
    std::cout << (passou ? "[OK]      " : "[FALHOU]  ") << "erro ao gravar o .asm  (módulo de erros)\n";
    if (!passou) std::cout << "          - mensagem obtida: " << mensagens.str();
    return passou;
}

} // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    const bool mostrar_saidas = argc > 1 && std::string(argv[1]) == "--saidas";
    std::filesystem::create_directories(PASTA_TEMPORARIA);

    const bool usar_mars = mars_disponivel();
    if (!usar_mars) {
        std::cout << "Java ou " << caminho_do_mars() << " não encontrado: os programas não serão "
                  << "executados no MARS (só a geração do .asm é conferida).\n\n";
    }

    const std::vector<CasoDeTeste> casos = montar_casos();
    int aprovados = 0;
    for (const CasoDeTeste& caso : casos) {
        if (executar_caso(caso, usar_mars, mostrar_saidas)) aprovados++;
    }
    const int total = static_cast<int>(casos.size()) + 1;
    if (testar_erro_de_gravacao()) aprovados++;

    std::cout << "\n" << aprovados << " de " << total << " casos passaram.\n";
    return aprovados == total ? 0 : 1;
}
