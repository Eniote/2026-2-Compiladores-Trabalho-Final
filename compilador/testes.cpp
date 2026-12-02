// Testes de ponta a ponta: rodam o executável compilador em cada programa, como um usuário rodaria,
// e conferem o código de saída, os erros de cada etapa e, nos programas válidos, a saída no MARS.
// Uso: testes_compilador [--saidas]

#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "mars.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

struct CasoDeTeste {
    std::string nome;
    std::string argumentos;                // o que vem depois de "compilador"
    std::string entrada;                   // o que o input() lê; vazio = não executa no MARS
    int codigo_esperado;                   // 0 = compilou, 1 = erro no programa, 2 = uso incorreto
    std::vector<std::string> trechos;      // pedaços que precisam aparecer na saída
};

const std::string PASTA = PASTA_TEMPORARIA;

// O que o compilador mostra depois do "== Execução no MARS ==", para um programa que terminou bem.
std::string execucao(const std::string& saida_do_programa) {
    return "== Execução no MARS ==\n\n" + saida_do_programa;
}

// "2 erros encontrados (Semântico: 2)."
std::string resumo(int quantidade, const std::string& etapa) {
    return std::format("{} {} ({}: {}).", quantidade, quantidade == 1 ? "erro encontrado" : "erros encontrados",
                       etapa, quantidade);
}

// Programa com erros semânticos: código 1, o resumo e nenhum .asm.
CasoDeTeste com_erros_semanticos(const std::string& programa, int quantidade) {
    return {programa, programa, "", 1, {resumo(quantidade, "Semântico"), "O código MIPS não foi gerado."}};
}

std::vector<CasoDeTeste> montar_casos() {
    return {
        // ---- Programas válidos, executados no MARS ----
        {"gcd", "gcd", "36\n24\n", 0, {"Compilado com sucesso", execucao("12\n")}},
        {"ordenacao", "ordenacao", "5\n3\n9\n1\n7\n2\n8\n6\n4\n0\n", 0,
         {execucao("0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n")}},
        {"precedencia", "precedencia", "5\n", 0, {execucao("14\n20\n3\n6\n3\n-5\n1\n0\n1\n0\n1\n0\n20\n")}},
        {"tabuada", "tabuada", "3\n", 0, {execucao("1\n2\n3\n2\n4\n6\n3\n6\n9\n1\n300\n")}},
        {"funcoes", "funcoes", "5\n9\n4\n", 0, {execucao("120\n5\n5\n")}},
        {"vetores", "vetores", "1\n2\n3\n4\n5\n", 0, {execucao("2\n4\n6\n8\n10\n30\n60\n")}},
        {"escopos (só compila)", "escopos", "", 0, {"Compilado com sucesso"}},
        {"caminho completo do .cm", std::string(PASTA_TESTES_SEMANTICO) + "/validos/gcd.cm", "", 0,
         {"Compilado com sucesso"}},

        // ---- Erros em tempo de execução ----
        {"divisão por zero", "divisao_por_zero", "0\n", 1,
         {"[Execução] linha 4: tentativa de dividir por zero\n"
          "     4 |     output(100 / x);\n"
          "       |                ^\n",
          resumo(1, "Execução"), "O programa terminou com erro em tempo de execução."}},
        {"índice fora do vetor", "indice_fora_do_vetor", "4\n", 1,
         {"[Execução] linha 5: acesso a v[4], fora dos limites do vetor (de 0 a 3)\n"
          "     5 |     v[i] = 10;\n"
          "       |     ^^\n",
          resumo(1, "Execução")}},

        // ---- Erros semânticos (os mesmos programas do testes_semantico) ----
        {"gcd_sem_declaracoes", "gcd_sem_declaracoes", "", 1,
         {"[Semântico] linha 11: a variável 'y' não foi declarada\n"
          "    11 |     x = input(); y = input();\n"
          "       |                  ^\n",
          resumo(2, "Semântico"), "O código MIPS não foi gerado."}},
        com_erros_semanticos("nao_declarados", 3),
        com_erros_semanticos("redeclaracoes", 3),
        com_erros_semanticos("declaracoes_void", 4),
        com_erros_semanticos("tipos", 8),
        com_erros_semanticos("chamadas", 9),
        com_erros_semanticos("retornos", 4),
        com_erros_semanticos("sem_main", 1),
        com_erros_semanticos("main_fora_do_lugar", 1),
        com_erros_semanticos("main_assinatura", 2),
        com_erros_semanticos("com_erros", 12),

        // ---- Outras etapas e linha de comando ----
        {"programa sem árvore (parser não ligado)", PASTA + "/sem_arvore.cm", "", 1,
         {"[Sintático] o parser ainda não está ligado", resumo(1, "Sintático")}},
        {"-o numa pasta que não existe", "gcd -o " + PASTA + "/pasta_que_nao_existe/gcd.asm", "", 1,
         {"[Geração de código] não foi possível criar o arquivo de saída", resumo(1, "Geração de código")}},
        {"sem argumentos", "", "", 2, {"Falta o programa a compilar.", "Uso: compilador"}},
        {"opção desconhecida", "gcd --xyz", "", 2, {"Opção desconhecida: --xyz"}},
        {"arquivo que não existe", "nao_existe.cm", "", 2, {"Não foi possível abrir o arquivo nao_existe.cm"}},
        {"arquivo de entrada que não existe", "gcd --entrada " + PASTA + "/nao_existe.txt", "", 2,
         {"O arquivo de entrada"}},
    };
}

// ---- Execução ----

std::string ler_arquivo(const std::string& caminho) {
    std::ifstream arquivo(caminho);
    std::stringstream conteudo;
    conteudo << arquivo.rdbuf();
    std::string texto = conteudo.str();
    std::erase(texto, '\r');
    return texto;
}

// Roda o compilador com a saída e os erros juntos num arquivo; devolve o código de saída.
int rodar_compilador(const std::string& argumentos, const std::string& arquivo_saida) {
    std::string comando = "\"" + std::string(CAMINHO_DO_COMPILADOR) + "\" " + argumentos + " > \"" +
                          arquivo_saida + "\" 2>&1";
#ifdef _WIN32
    // O cmd.exe tira as aspas do começo e do fim da linha; as de fora protegem as do caminho.
    comando = "\"" + comando + "\"";
    return std::system(comando.c_str());
#else
    const int resultado = std::system(comando.c_str());
    return WIFEXITED(resultado) ? WEXITSTATUS(resultado) : -1;
#endif
}

bool executar_caso(const CasoDeTeste& caso, int numero, bool mostrar_saidas) {
    const std::string base = PASTA + "/caso" + std::to_string(numero);
    std::string argumentos = caso.argumentos;
    // Os .asm vão para a pasta temporária (o -o do caso, se houver, vem depois e vale).
    if (!argumentos.empty() && caso.codigo_esperado != 2) {
        argumentos = "-o \"" + base + ".asm\" " + argumentos;
    }
    argumentos += " --sem-cores";
    if (!caso.entrada.empty()) {
        std::ofstream(base + "_entrada.txt") << caso.entrada;
        argumentos += " --entrada \"" + base + "_entrada.txt\"";
    }

    const int codigo = rodar_compilador(argumentos, base + "_saida.txt");
    const std::string saida = ler_arquivo(base + "_saida.txt");

    std::vector<std::string> falhas;
    if (codigo != caso.codigo_esperado) {
        falhas.push_back(std::format("esperava o código de saída {}, veio {}", caso.codigo_esperado, codigo));
    }
    for (const std::string& trecho : caso.trechos) {
        if (saida.find(trecho) == std::string::npos) falhas.push_back("faltou na saída: \"" + trecho + "\"");
    }

    const bool passou = falhas.empty();
    std::cout << (passou ? "[OK]      " : "[FALHOU]  ") << caso.nome << "  (código " << codigo << ")\n";
    for (const std::string& falha : falhas) {
        std::cout << "          - " << falha << "\n";
    }
    if (mostrar_saidas || !passou) {
        std::istringstream linhas(saida);
        std::string linha;
        while (std::getline(linhas, linha)) std::cout << "          | " << linha << "\n";
    }
    return passou;
}

} // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    const bool mostrar_saidas = argc > 1 && std::string(argv[1]) == "--saidas";
    std::filesystem::create_directories(PASTA);
    // Um .cm que existe mas não tem árvore montada à mão.
    std::ofstream(PASTA + "/sem_arvore.cm") << "void main(void) { }\n";

    const bool usar_mars = mars_disponivel();
    if (!usar_mars) {
        std::cout << "Java ou " << caminho_do_mars() << " não encontrado: os casos que executam no MARS "
                  << "serão pulados.\n\n";
    }

    const std::vector<CasoDeTeste> casos = montar_casos();
    int aprovados = 0;
    int pulados = 0;
    for (size_t i = 0; i < casos.size(); i++) {
        if (!usar_mars && !casos[i].entrada.empty()) {
            std::cout << "[PULADO]  " << casos[i].nome << "\n";
            pulados++;
        } else if (executar_caso(casos[i], static_cast<int>(i + 1), mostrar_saidas)) {
            aprovados++;
        }
    }

    const int total = static_cast<int>(casos.size()) - pulados;
    std::cout << "\n" << aprovados << " de " << total << " casos passaram.\n";
    return aprovados == total ? 0 : 1;
}
