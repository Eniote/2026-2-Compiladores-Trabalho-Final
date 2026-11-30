// Executável gerador: compila os programas de exemplo e grava o assembly MIPS em gerador/saidas/.
//   gerador [--tabela] [--arvore] [--asm] [--executar] [--listar] [exemplos...]
// Com o parser pronto: yyparse(); compilar(raiz, tabela, opcoes, std::cout); gerar_codigo(raiz, caminho);

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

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

struct OpcoesDoGerador {
    OpcoesDoCompilador compilador;
    bool mostrar_asm = false;  // imprime o .asm gerado no terminal
    bool executar = false;     // roda o .asm no MARS logo depois de gerar
};

void configurar_terminal_para_utf8() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
}

void listar_exemplos() {
    std::cout << "Exemplos disponíveis:\n";
    for (const ProgramaDeExemplo& exemplo : programas_de_exemplo()) {
        std::cout << "  " << exemplo.nome << " - " << exemplo.descricao << "\n";
    }
}

void imprimir_arquivo(const std::string& caminho) {
    std::ifstream arquivo(caminho);
    std::cout << arquivo.rdbuf();
}

// A última etapa do fluxo: grava o .asm e, se pedido, mostra e executa no MARS.
bool gerar_e_executar(const NoArvore* raiz, const std::string& caminho, const OpcoesDoGerador& opcoes) {
    std::cout << "\n== Geração de código ==\n\n";
    if (!gerar_codigo(raiz, caminho)) {
        imprimir_resumo_de_erros(std::cout);
        return false;
    }
    std::cout << "Código MIPS gravado em " << caminho << "\n";

    if (opcoes.mostrar_asm) {
        std::cout << "\n== Assembly ==\n\n";
        imprimir_arquivo(caminho);
    }
    if (opcoes.executar) {
        std::cout << "\n== Execução no MARS ==\n\n";
        if (!mars_disponivel()) {
            std::cout << "Não foi possível executar: é preciso ter o Java instalado e o arquivo "
                      << caminho_do_mars() << ".\n";
        } else if (executar_no_mars(caminho) == 1) {
            std::cout << "\nO programa terminou com erro em tempo de execução.\n";
        }
    } else {
        std::cout << "Para executar no MARS: java -jar " << caminho_do_mars() << " nc " << caminho << "\n";
    }
    return true;
}

// Compila um exemplo e, se não houve erro, grava o .asm. Devolve true se o .asm foi gravado.
bool processar_exemplo(const ProgramaDeExemplo& exemplo, const OpcoesDoGerador& opcoes) {
    std::cout << "\n############ Programa: " << exemplo.nome << " (" << exemplo.descricao << ") ############\n";

    limpar_erros();
    definir_codigo_fonte(exemplo.codigo_fonte);

    NoArvore* raiz = exemplo.montar_arvore();
    TabelaSimbolos tabela;
    bool gravado = false;
    if (compilar(raiz, tabela, opcoes.compilador, std::cout)) {
        gravado = gerar_e_executar(raiz, std::string(PASTA_DAS_SAIDAS) + "/" + exemplo.nome + ".asm", opcoes);
    }

    liberar_arvore(raiz);
    return gravado;
}

} // namespace

int main(int argc, char* argv[]) {
    configurar_terminal_para_utf8();

    OpcoesDoGerador opcoes;
    std::vector<const ProgramaDeExemplo*> escolhidos;
    for (int i = 1; i < argc; i++) {
        const std::string argumento = argv[i];
        if (argumento == "--tabela") {
            opcoes.compilador.mostrar_tabela = true;
        } else if (argumento == "--arvore") {
            opcoes.compilador.mostrar_arvore = true;
        } else if (argumento == "--asm") {
            opcoes.mostrar_asm = true;
        } else if (argumento == "--executar") {
            opcoes.executar = true;
        } else if (argumento == "--listar") {
            listar_exemplos();
            return 0;
        } else if (const ProgramaDeExemplo* exemplo = buscar_exemplo(argumento)) {
            escolhidos.push_back(exemplo);
        } else {
            std::cerr << "Opção ou exemplo desconhecido: " << argumento << "\n\n";
            listar_exemplos();
            return 2;
        }
    }
    if (escolhidos.empty()) {
        for (const ProgramaDeExemplo& exemplo : programas_de_exemplo()) {
            escolhidos.push_back(&exemplo);
        }
    }

    std::filesystem::create_directories(PASTA_DAS_SAIDAS);
    bool todos_gravados = true;
    for (const ProgramaDeExemplo* exemplo : escolhidos) {
        todos_gravados = processar_exemplo(*exemplo, opcoes) && todos_gravados;
    }
    return todos_gravados ? 0 : 1;
}
