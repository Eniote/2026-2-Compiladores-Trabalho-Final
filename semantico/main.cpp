// Analisador semântico do C- (entrega 3).
//
// Uso:
//   semantico                          executa todos os programas de exemplo
//   semantico gcd ordenacao            executa só os exemplos citados
//   semantico --tabela --arvore gcd    também mostra a tabela de símbolos e a árvore anotada
//   semantico --fonte com_erros        também mostra o código-fonte com as linhas numeradas
//   semantico --listar                 lista os exemplos disponíveis
//
// Enquanto o parser (with_lexer/sintatico.y) não devolve a raiz da árvore, os
// programas vêm de exemplos.cpp, com a árvore montada à mão. Quando o parser
// estiver pronto, o fluxo para um arquivo .cm fica:
//   carregar_codigo_fonte(caminho);  yyparse();  compilar(raiz_do_parser, tabela, opcoes, std::cout);

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "compilador.h"
#include "erros.h"
#include "exemplos.h"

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
    // Sem isto o console do Windows mostra lixo no lugar de acentos, ├ e └.
    SetConsoleOutputCP(CP_UTF8);
#endif
}

void listar_exemplos() {
    std::cout << "Exemplos disponíveis:\n";
    for (const ProgramaDeExemplo& exemplo : programas_de_exemplo()) {
        std::cout << "  " << exemplo.nome << " - " << exemplo.descricao << "\n";
    }
}

void imprimir_fonte_numerado(const std::string& fonte) {
    std::istringstream entrada(fonte);
    std::string linha;
    int numero = 1;
    while (std::getline(entrada, linha)) {
        std::string texto_numero = std::to_string(numero++);
        texto_numero.insert(0, texto_numero.size() < 4 ? 4 - texto_numero.size() : 0, ' ');
        std::cout << texto_numero << " | " << linha << "\n";
    }
}

// Executa o compilador (a partir do semântico) para um programa de exemplo.
// Devolve true se o programa não teve erros.
bool processar_exemplo(const ProgramaDeExemplo& exemplo, const OpcoesDoCompilador& opcoes, bool mostrar_fonte) {
    std::cout << "\n############ Programa: " << exemplo.nome << " (" << exemplo.descricao << ") ############\n";

    // Cada programa começa do zero: sem erros de um programa anterior.
    limpar_erros();
    definir_codigo_fonte(exemplo.codigo_fonte);

    if (mostrar_fonte) {
        std::cout << "\n== Código-fonte ==\n\n";
        imprimir_fonte_numerado(exemplo.codigo_fonte);
    }

    // Aqui entra a raiz que o parser vai entregar.
    NoArvore* raiz = exemplo.montar_arvore();
    TabelaSimbolos tabela;
    const bool correto = compilar(raiz, tabela, opcoes, std::cout);

    liberar_arvore(raiz);
    return correto;
}

} // namespace

int main(int argc, char* argv[]) {
    configurar_terminal_para_utf8();

    OpcoesDoCompilador opcoes;
    bool mostrar_fonte = false;
    std::vector<const ProgramaDeExemplo*> escolhidos;

    for (int i = 1; i < argc; i++) {
        const std::string argumento = argv[i];
        if (argumento == "--tabela") {
            opcoes.mostrar_tabela = true;
        } else if (argumento == "--arvore") {
            opcoes.mostrar_arvore = true;
        } else if (argumento == "--fonte") {
            mostrar_fonte = true;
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

    bool todos_corretos = true;
    for (const ProgramaDeExemplo* exemplo : escolhidos) {
        todos_corretos = processar_exemplo(*exemplo, opcoes, mostrar_fonte) && todos_corretos;
    }
    return todos_corretos ? 0 : 1;
}
