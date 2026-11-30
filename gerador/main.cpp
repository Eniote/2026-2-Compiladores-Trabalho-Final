// Executável gerador: compila os programas de exemplo e grava o assembly MIPS em gerador/saidas/.
//   gerador [--listar] [exemplos...]
// Com o parser pronto: yyparse(); compilar(raiz, tabela, opcoes, std::cout); gerar_codigo(raiz, caminho);

#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "compilador.h"
#include "erros.h"
#include "exemplos.h"
#include "gerador_mips.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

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

// Compila um exemplo e, se não houve erro, grava o .asm. Devolve true se o .asm foi gravado.
bool processar_exemplo(const ProgramaDeExemplo& exemplo) {
    std::cout << "\n############ Programa: " << exemplo.nome << " (" << exemplo.descricao << ") ############\n";

    limpar_erros();
    definir_codigo_fonte(exemplo.codigo_fonte);

    NoArvore* raiz = exemplo.montar_arvore();
    TabelaSimbolos tabela;
    bool gravado = false;
    if (compilar(raiz, tabela, OpcoesDoCompilador{}, std::cout)) {
        const std::string caminho = std::string(PASTA_DAS_SAIDAS) + "/" + exemplo.nome + ".asm";
        gravado = gerar_codigo(raiz, caminho);
        if (gravado) {
            std::cout << "Código MIPS gravado em " << caminho << "\n";
        }
    }

    liberar_arvore(raiz);
    return gravado;
}

} // namespace

int main(int argc, char* argv[]) {
    configurar_terminal_para_utf8();

    std::vector<const ProgramaDeExemplo*> escolhidos;
    for (int i = 1; i < argc; i++) {
        const std::string argumento = argv[i];
        if (argumento == "--listar") {
            listar_exemplos();
            return 0;
        }
        if (const ProgramaDeExemplo* exemplo = buscar_exemplo(argumento)) {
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
        todos_gravados = processar_exemplo(*exemplo) && todos_gravados;
    }
    return todos_gravados ? 0 : 1;
}
