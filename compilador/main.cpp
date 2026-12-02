// Executável compilador: o compilador completo do C-, do .cm ao assembly MIPS (como o main.c do TINY).
//   compilador <programa.cm> [-o saida.asm] [--fonte] [--arvore] [--tabela] [--asm] [--executar] [--entrada arquivo]
//              [--cores | --sem-cores]
// Fluxo: obter a árvore (origem_da_arvore.h) -> semântico (compilar) -> geração de código (gerar_codigo)
//        -> com --executar, o .asm roda no MARS (execucao.h).
// Código de saída: 0 = compilou, 1 = houve erro no programa, 2 = uso incorreto (opção ou arquivo).

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "compilador.h"
#include "erros.h"
#include "execucao.h"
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
    std::string programa;            // o .cm (ou só o nome, enquanto o parser não está ligado)
    std::string saida;               // o .asm; vazio = <nome do programa>.asm na pasta atual
    bool mostrar_fonte = false;      // o código-fonte com as linhas numeradas
    bool mostrar_arvore = false;     // a árvore anotada pelo semântico
    bool mostrar_tabela = false;     // a tabela de símbolos
    bool mostrar_asm = false;        // o assembly gerado
    bool executar = false;           // roda o .asm no MARS depois de gerar
    std::string arquivo_de_entrada;  // o que o input() lê na execução; vazio = teclado
};

void configurar_terminal_para_utf8() {
#ifdef _WIN32
    // Sem isto o console do Windows mostra lixo no lugar de acentos, ├ e └.
    SetConsoleOutputCP(CP_UTF8);
#endif
}

void mostrar_uso() {
    std::cerr << "Uso: compilador <programa.cm> [opções]\n"
                 "  -o saida.asm       onde gravar o assembly (padrão: <programa>.asm na pasta atual)\n"
                 "  --fonte            mostra o código-fonte com as linhas numeradas\n"
                 "  --arvore           mostra a árvore sintática anotada pelo semântico\n"
                 "  --tabela           mostra a tabela de símbolos\n"
                 "  --asm              mostra o assembly gerado\n"
                 "  --executar         roda o programa no MARS (o input() lê do teclado)\n"
                 "  --entrada arquivo  roda o programa no MARS lendo o input() do arquivo\n"
                 "  --cores            mensagens de erro sempre coloridas (ex.: no console do CLion)\n"
                 "  --sem-cores        mensagens de erro sem cores\n";
}

void imprimir_titulo(const std::string& titulo) {
    std::cout << "\n== " << titulo << " ==\n\n";
}

void imprimir_fonte_numerado(const std::string& caminho) {
    std::ifstream arquivo(caminho);
    std::string linha;
    int numero = 1;
    while (std::getline(arquivo, linha)) {
        if (!linha.empty() && linha.back() == '\r') linha.pop_back();
        std::string texto_numero = std::to_string(numero++);
        texto_numero.insert(0, texto_numero.size() < 4 ? 4 - texto_numero.size() : 0, ' ');
        std::cout << texto_numero << " | " << linha << "\n";
    }
}

void imprimir_arquivo(const std::string& caminho) {
    std::ifstream arquivo(caminho);
    std::cout << arquivo.rdbuf();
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
        } else if (argumento == "--entrada") {
            if (i + 1 >= argc) {
                std::cerr << "A opção --entrada precisa do nome do arquivo de entrada.\n";
                return false;
            }
            opcoes.arquivo_de_entrada = argv[++i];
            opcoes.executar = true;
            if (!std::filesystem::exists(opcoes.arquivo_de_entrada)) {
                std::cerr << "O arquivo de entrada " << opcoes.arquivo_de_entrada << " não existe.\n";
                return false;
            }
        } else if (argumento == "--fonte") {
            opcoes.mostrar_fonte = true;
        } else if (argumento == "--arvore") {
            opcoes.mostrar_arvore = true;
        } else if (argumento == "--tabela") {
            opcoes.mostrar_tabela = true;
        } else if (argumento == "--asm") {
            opcoes.mostrar_asm = true;
        } else if (argumento == "--executar") {
            opcoes.executar = true;
        } else if (argumento == "--cores") {
            definir_cores(ModoDeCores::Sempre);
        } else if (argumento == "--sem-cores") {
            definir_cores(ModoDeCores::Nunca);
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
    if (opcoes.mostrar_fonte) {
        imprimir_titulo("Código-fonte");
        imprimir_fonte_numerado(caminho);
    }

    NoArvore* raiz = obter_arvore(caminho);
    TabelaSimbolos tabela;  // vive até o fim, porque a árvore anotada aponta para os símbolos dela
    OpcoesDoCompilador opcoes_do_semantico;
    opcoes_do_semantico.mostrar_relatorio = false;
    opcoes_do_semantico.mostrar_arvore = opcoes.mostrar_arvore;
    opcoes_do_semantico.mostrar_tabela = opcoes.mostrar_tabela;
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

    if (opcoes.mostrar_asm) {
        imprimir_titulo("Assembly");
        imprimir_arquivo(saida);
    }
    std::cout << "\nCompilado com sucesso: " << saida << " (" << instrucoes << " instruções)\n";

    if (opcoes.executar) {
        imprimir_titulo("Execução no MARS");
        if (!executar_programa(saida, opcoes.arquivo_de_entrada)) {
            return terminar_com_erros("O programa terminou com erro em tempo de execução.");
        }
    }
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
