// Testes do gerador: cada caso gera o .asm de um programa (árvore montada à mão) e roda no MARS
// com entradas fixas, comparando a saída e o código de saída com os esperados.
// Uso: testes_gerador [--saidas]

#include <algorithm>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "arvores_gerador.h"
#include "compilador.h"
#include "erros.h"
#include "exemplos.h"
#include "gerador_mips.h"
#include "mars.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

struct Execucao {
    std::string entrada;          // o que o programa lê com input(), um número por linha
    std::string saida_esperada;   // o que o programa escreve com output()
    int codigo_esperado = 0;      // 1 quando o programa deve parar com erro em tempo de execução
};

struct CasoDeTeste {
    std::string nome;
    std::string arquivo;          // .cm em gerador/testes (árvore em arvores_gerador.cpp), ou um exemplo do semântico
    std::vector<Execucao> execucoes;
};

std::vector<CasoDeTeste> montar_casos() {
    return {
        {"gcd do apêndice A", "gcd",
         {{"36\n24\n", "12"}, {"17\n5\n", "1"}, {"100\n75\n", "25"}}},
        {"ordenação do apêndice A", "ordenacao",
         {{"5\n3\n9\n1\n7\n2\n8\n6\n4\n0\n", "0\n1\n2\n3\n4\n5\n6\n7\n8\n9"},
          {"10\n-3\n7\n7\n0\n100\n-50\n2\n1\n9\n", "-50\n-3\n0\n1\n2\n7\n7\n9\n10\n100"}}},
        {"precedência e comparações", "precedencia.cm",
         {{"5\n", "14\n20\n3\n6\n3\n-5\n1\n0\n1\n0\n1\n0\n20"}}},
        {"while aninhado, if/else e bloco", "tabuada.cm",
         {{"3\n", "1\n2\n3\n2\n4\n6\n3\n6\n9\n1\n300"}, {"2\n", "1\n2\n2\n4\n0"}}},
        {"recursão e argumentos", "funcoes.cm",
         {{"5\n9\n4\n", "120\n5\n5"}, {"0\n3\n10\n", "1\n-7\n5"}}},
        {"vetor local e por referência", "vetores.cm",
         {{"1\n2\n3\n4\n5\n", "2\n4\n6\n8\n10\n30\n60"}}},
        {"divisão por zero", "divisao_por_zero.cm",
         {{"4\n", "25\n1"},
          {"0\n", "Erro na linha 4: tentativa de dividir por zero", 1}}},
        {"índice fora do vetor", "indice_fora_do_vetor.cm",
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

// A árvore vem do exemplo do semântico ou da lista de arvores_gerador.cpp.
NoArvore* montar_arvore(const std::string& arquivo) {
    if (const ProgramaDeExemplo* exemplo = buscar_exemplo(arquivo)) return exemplo->montar_arvore();
    const ArvoreMontada* arvore = buscar_arvore_montada(arvores_do_gerador(), arquivo);
    return arvore != nullptr ? arvore->montar() : nullptr;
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

    NoArvore* raiz = montar_arvore(caso.arquivo);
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
    NoArvore* raiz = montar_arvore("divisao_por_zero.cm");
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
