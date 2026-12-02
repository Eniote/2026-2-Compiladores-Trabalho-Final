// Testes de ponta a ponta: rodam o compilador em cada programa e conferem o código de saída e a saída.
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

#ifndef _WIN32
#include <sys/wait.h>  // WIFEXITED, WEXITSTATUS
#endif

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

// O caminho entre aspas, para a linha de comando.
std::string aspas(const std::string& caminho) {
    return "\"" + caminho + "\"";
}

// Um .cm dos testes do semântico ("validos/gcd") ou do gerador ("tabuada").
std::string do_semantico(const std::string& programa) {
    return aspas(std::string(PASTA_TESTES_SEMANTICO) + "/" + programa + ".cm");
}
std::string do_gerador(const std::string& programa) {
    return aspas(std::string(PASTA_TESTES_GERADOR) + "/" + programa + ".cm");
}

// Um .cm escrito pelo próprio teste na pasta temporária (os programas com erros léxicos e sintáticos).
std::string temporario(const std::string& programa) {
    return aspas(PASTA + "/" + programa + ".cm");
}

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
    return {programa, do_semantico("erros/" + programa), "", 1,
            {resumo(quantidade, "Semântico"), "O código MIPS não foi gerado."}};
}

std::vector<CasoDeTeste> montar_casos() {
    return {
        // ---- Programas válidos, executados no MARS ----
        {"gcd", do_semantico("validos/gcd"), "36\n24\n", 0, {"Compilado com sucesso", execucao("12\n")}},
        {"ordenacao", do_semantico("validos/ordenacao"), "5\n3\n9\n1\n7\n2\n8\n6\n4\n0\n", 0,
         {execucao("0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n")}},
        {"precedencia", do_gerador("precedencia"), "5\n", 0,
         {execucao("14\n20\n3\n6\n3\n-5\n1\n0\n1\n0\n1\n0\n20\n")}},
        {"tabuada", do_gerador("tabuada"), "3\n", 0, {execucao("1\n2\n3\n2\n4\n6\n3\n6\n9\n1\n300\n")}},
        {"funcoes", do_gerador("funcoes"), "5\n9\n4\n", 0, {execucao("120\n5\n5\n")}},
        {"vetores", do_gerador("vetores"), "1\n2\n3\n4\n5\n", 0, {execucao("2\n4\n6\n8\n10\n30\n60\n")}},
        {"escopos (só compila)", do_semantico("validos/escopos"), "", 0, {"Compilado com sucesso"}},

        // ---- Erros em tempo de execução ----
        {"divisão por zero", do_gerador("divisao_por_zero"), "0\n", 1,
         {"[Execução] linha 4: tentativa de dividir por zero\n"
          "     4 |     output(100 / x);\n"
          "       |                ^\n",
          resumo(1, "Execução"), "O programa terminou com erro em tempo de execução."}},
        {"índice fora do vetor", do_gerador("indice_fora_do_vetor"), "4\n", 1,
         {"[Execução] linha 5: acesso a v[4], fora dos limites do vetor (de 0 a 3)\n"
          "     5 |     v[i] = 10;\n"
          "       |     ^^\n",
          resumo(1, "Execução")}},

        // ---- Erros semânticos (os mesmos programas do testes_semantico) ----
        {"gcd_sem_declaracoes", do_semantico("erros/gcd_sem_declaracoes"), "", 1,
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

        // ---- Erros léxicos e sintáticos (o semântico não roda) ----
        {"erro sintático (common_files/input.txt)", aspas(std::string(PASTA_COMMON_FILES) + "/input.txt"), "", 1,
         {"[Sintático] linha 6: era esperado ')' antes de ','\n"
          "     6 |     else return(v, u-u/v*v);\n"
          "       |                  ^\n",
          resumo(1, "Sintático"), "O código MIPS não foi gerado."}},
        {"falta o ';' antes do else", temporario("falta_ponto_e_virgula"), "", 1,
         {"[Sintático] linha 2: era esperado ';' antes de 'else'\n"
          "     2 |     if (a == 0) return 1 else return a;\n"
          "       |                          ^^^^\n",
          resumo(1, "Sintático")}},
        {"caractere inválido", temporario("caractere_invalido"), "", 1,
         {"[Léxico] linha 2: caractere inválido '$'\n"
          "     2 |     int total$;\n"
          "       |              ^\n",
          resumo(1, "Léxico"), "O código MIPS não foi gerado."}},
        {"erro léxico e sintático na mesma linha", temporario("lexico_e_sintatico"), "", 1,
         {"[Léxico] linha 3: caractere inválido '@'", "[Sintático] linha 3: era esperado ';' antes de '3'",
          "2 erros encontrados (Léxico: 1, Sintático: 1)."}},
        {"comentário sem fechamento", temporario("comentario_aberto"), "", 1,
         {"[Léxico] linha 2: comentário sem o */ de fechamento\n"
          "     2 |     int x; /* o comentário não fecha\n"
          "       |            ^^\n",
          "[Sintático] linha 2: o arquivo terminou antes do fim do programa"}},

        // ---- Outras etapas e linha de comando ----
        {"-o numa pasta que não existe",
         do_semantico("validos/gcd") + " -o " + aspas(PASTA + "/pasta_que_nao_existe/gcd.asm"), "", 1,
         {"[Geração de código] não foi possível criar o arquivo de saída", resumo(1, "Geração de código")}},
        {"sem argumentos", "", "", 2, {"Falta o programa a compilar.", "Uso: compilador"}},
        {"opção desconhecida", do_semantico("validos/gcd") + " --xyz", "", 2, {"Opção desconhecida: --xyz"}},
        {"arquivo que não existe", "nao_existe.cm", "", 2, {"Não foi possível abrir o arquivo nao_existe.cm"}},
        {"arquivo de entrada que não existe",
         do_semantico("validos/gcd") + " --entrada " + aspas(PASTA + "/nao_existe.txt"), "", 2,
         {"O arquivo de entrada"}},
    };
}

// Os programas com erros léxicos e sintáticos, curtos o bastante para ficarem aqui.
void escrever_programas_com_erros() {
    std::ofstream(PASTA + "/falta_ponto_e_virgula.cm") << "int f(int a) {\n"
                                                         "    if (a == 0) return 1 else return a;\n"
                                                         "}\n";
    std::ofstream(PASTA + "/caractere_invalido.cm") << "void main(void) {\n"
                                                      "    int total$;\n"
                                                      "    total = 1;\n"
                                                      "}\n";
    std::ofstream(PASTA + "/lexico_e_sintatico.cm") << "void main(void) {\n"
                                                      "    int x;\n"
                                                      "    x = 2 @ 3;\n"
                                                      "}\n";
    std::ofstream(PASTA + "/comentario_aberto.cm") << "void main(void) {\n"
                                                     "    int x; /* o comentário não fecha\n"
                                                     "    x = 1;\n"
                                                     "}\n";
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
    escrever_programas_com_erros();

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
