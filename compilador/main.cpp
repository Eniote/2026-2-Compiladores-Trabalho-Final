// Executável compilador: o compilador completo do C-, do .cm ao assembly MIPS (como o main.c do TINY).
//   compilador <programa.cm> [-o saida.asm]
// Fluxo: obter a árvore (origem_da_arvore.h) -> semântico (compilar) -> geração de código (gerar_codigo).
// Código de saída: 0 = compilou, 1 = houve erro no programa, 2 = uso incorreto (opção ou arquivo).

#include <filesystem>
#include <iostream>
#include <string>

#include "compilador.h"
#include "erros.h"
#include "gerador_mips.h"
#include "origem_da_arvore.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

constexpr int SAIDA_OK = 0;
constexpr int SAIDA_ERRO_NO_PROGRAMA = 1;
constexpr int SAIDA_USO_INCORRETO = 2;

struct OpcoesDaLinhaDeComando {
    std::string programa;  // o .cm (ou só o nome, enquanto o parser não está ligado)
    std::string saida;     // o .asm; vazio = <nome do programa>.asm na pasta atual
};

void configurar_terminal_para_utf8() {
#ifdef _WIN32
    // Sem isto o console do Windows mostra lixo no lugar de acentos, ├ e └.
    SetConsoleOutputCP(CP_UTF8);
#endif
}

void mostrar_uso() {
    std::cerr << "Uso: compilador <programa.cm> [-o saida.asm]\n";
}

// Lê os argumentos; devolve false (depois de explicar o problema) se algo estiver errado.
bool ler_argumentos(int argc, char* argv[], OpcoesDaLinhaDeComando& opcoes) {
    for (int i = 1; i < argc; i++) {
        const std::string argumento = argv[i];
        if (argumento == "-o") {
            if (i + 1 >= argc) {
                std::cerr << "A opção -o precisa do nome do arquivo de saída.\n";
                return false;
            }
            opcoes.saida = argv[++i];
        } else if (argumento.starts_with("-")) {
            std::cerr << "Opção desconhecida: " << argumento << "\n";
            return false;
        } else if (opcoes.programa.empty()) {
            opcoes.programa = argumento;
        } else {
            std::cerr << "Só um programa por vez (sobrou " << argumento << ").\n";
            return false;
        }
    }
    if (opcoes.programa.empty()) {
        std::cerr << "Falta o programa a compilar.\n";
        return false;
    }
    return true;
}

// Mostra o resumo dos erros e o que deixou de ser feito por causa deles.
int terminar_com_erros(const std::string& o_que_nao_foi_feito) {
    std::cout.flush();
    std::cerr << "\n";
    imprimir_resumo_de_erros(std::cerr);
    std::cerr << o_que_nao_foi_feito << "\n";
    return SAIDA_ERRO_NO_PROGRAMA;
}

int compilar_programa(const OpcoesDaLinhaDeComando& opcoes) {
    const std::string caminho = localizar_fonte(opcoes.programa);
    // O código-fonte fica guardado para as mensagens de erro mostrarem a linha.
    if (!carregar_codigo_fonte(caminho)) {
        std::cerr << "Não foi possível abrir o arquivo " << opcoes.programa << "\n";
        return SAIDA_USO_INCORRETO;
    }
    std::cout << "Compilando " << caminho << "\n";

    NoArvore* raiz = obter_arvore(caminho);
    TabelaSimbolos tabela;  // vive até o fim, porque a árvore anotada aponta para os símbolos dela
    OpcoesDoCompilador opcoes_do_semantico;
    opcoes_do_semantico.mostrar_relatorio = false;
    if (!compilar(raiz, tabela, opcoes_do_semantico, std::cout)) {
        liberar_arvore(raiz);
        return terminar_com_erros("O código MIPS não foi gerado.");
    }

    const std::string saida = opcoes.saida.empty()
        ? std::filesystem::path(caminho).stem().string() + ".asm"
        : opcoes.saida;
    int instrucoes = 0;
    const bool gravado = gerar_codigo(raiz, saida, &instrucoes);
    liberar_arvore(raiz);
    if (!gravado) {
        return terminar_com_erros("O código MIPS não foi gravado.");
    }

    std::cout << "Compilado com sucesso: " << saida << " (" << instrucoes << " instruções)\n";
    return SAIDA_OK;
}

} // namespace

int main(int argc, char* argv[]) {
    configurar_terminal_para_utf8();

    OpcoesDaLinhaDeComando opcoes;
    if (!ler_argumentos(argc, argv, opcoes)) {
        mostrar_uso();
        return SAIDA_USO_INCORRETO;
    }
    return compilar_programa(opcoes);
}
