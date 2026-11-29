// Testes do analisador semântico.
//
// Cada caso tem:
//   - um programa C- em semantico/testes (validos/ ou erros/);
//   - a árvore que o parser geraria para ele, montada à mão (montar_arvore.h);
//   - os erros esperados, na ordem em que o semântico deve encontrá-los
//     (linha + um trecho da mensagem);
//   - opcionalmente, conferências na árvore anotada e na tabela
//     (escopo de cada uso, posições de memória).
//
// Quando o parser estiver pronto, a árvore montada à mão de cada caso pode ser
// trocada pela que ele devolve para o mesmo arquivo .cm.
//
// Uso:
//   testes_semantico              mostra só o resultado de cada caso
//   testes_semantico --mensagens  mostra também as mensagens de erro de cada caso

#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "analisador_semantico.h"
#include "erros.h"
#include "exemplos.h"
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

struct ErroEsperado {
    int linha;
    std::string trecho;  // pedaço que precisa aparecer na mensagem
};

// Lista de problemas encontrados num caso de teste.
using Falhas = std::vector<std::string>;

struct CasoDeTeste {
    std::string nome;
    std::string arquivo;  // relativo a semantico/testes
    std::function<NoArvore*()> montar_arvore;
    std::vector<ErroEsperado> erros_esperados;
    std::function<void(const NoArvore* raiz, Falhas& falhas)> conferir_anotacoes;
};

// ---- Ajudantes para conferir a árvore anotada ----

// Procura, em profundidade, o primeiro nó de expressão com esse nome nessa linha.
const NoArvore* encontrar_uso(const NoArvore* no, const std::string& nome, int linha) {
    for (; no != nullptr; no = no->irmao) {
        if (no->tipo_no == TipoNo::Expressao && no->nome == nome && no->linha == linha) return no;
        for (const NoArvore* filho : no->filho) {
            if (const NoArvore* achado = encontrar_uso(filho, nome, linha)) return achado;
        }
    }
    return nullptr;
}

// Confere se o uso de "nome" na "linha" foi ligado a um símbolo do nível esperado.
void conferir_nivel(const NoArvore* raiz, const std::string& nome, int linha, int nivel, Falhas& falhas) {
    const NoArvore* uso = encontrar_uso(raiz, nome, linha);
    const std::string descricao = "'" + nome + "' da linha " + std::to_string(linha);
    if (uso == nullptr) {
        falhas.push_back("não achei o uso de " + descricao + " na árvore");
    } else if (uso->simbolo == nullptr) {
        falhas.push_back(descricao + " ficou sem símbolo anotado");
    } else if (uso->simbolo->nivel != nivel) {
        falhas.push_back(descricao + " deveria apontar para o nível " + std::to_string(nivel) +
                         ", mas aponta para o nível " + std::to_string(uso->simbolo->nivel));
    }
}

void conferir(bool condicao, const std::string& descricao, Falhas& falhas) {
    if (!condicao) falhas.push_back(descricao);
}

// ---- Casos de teste ----

std::vector<CasoDeTeste> montar_casos() {
    std::vector<CasoDeTeste> casos;

    // ---------------- Programas válidos ----------------

    casos.push_back({"gcd do apêndice A", "validos/gcd.cm", buscar_exemplo("gcd")->montar_arvore, {}, {}});

    casos.push_back({"ordenação do apêndice A", "validos/ordenacao.cm",
        buscar_exemplo("ordenacao")->montar_arvore, {},
        [](const NoArvore* raiz, Falhas& falhas) {
            // O x de minloc é a variável local (nível 1), e não o vetor global.
            conferir_nivel(raiz, "x", 8, 1, falhas);
            // O x do main é o vetor global (nível 0).
            conferir_nivel(raiz, "x", 36, 0, falhas);
            // O t do sort está no bloco do while (nível 2).
            conferir_nivel(raiz, "t", 25, 2, falhas);

            // Posições de memória.
            const NoArvore* vetor_x = encontrar_uso(raiz, "x", 36);
            if (vetor_x != nullptr && vetor_x->simbolo != nullptr) {
                const Simbolo& x = *vetor_x->simbolo;
                conferir(x.armazenamento == Armazenamento::Global && x.deslocamento == 0 && x.tamanho == 40,
                         "o vetor global x deveria estar em global +0 com 40 bytes", falhas);
            }
            const NoArvore* uso_t = encontrar_uso(raiz, "t", 25);
            if (uso_t != nullptr && uso_t->simbolo != nullptr) {
                conferir(uso_t->simbolo->armazenamento == Armazenamento::Local && uso_t->simbolo->deslocamento == 8,
                         "t deveria ser local +8 (depois de i e k do sort)", falhas);
            }
            const NoArvore* uso_minloc = encontrar_uso(raiz, "minloc", 24);
            if (uso_minloc != nullptr && uso_minloc->simbolo != nullptr) {
                conferir(uso_minloc->simbolo->tamanho_das_locais == 12,
                         "minloc deveria ter 12 bytes de variáveis locais (i, x, k)", falhas);
            }
            const NoArvore* uso_high = encontrar_uso(raiz, "high", 10);
            if (uso_high != nullptr && uso_high->simbolo != nullptr) {
                conferir(uso_high->simbolo->armazenamento == Armazenamento::Parametro &&
                         uso_high->simbolo->deslocamento == 8,
                         "high deveria ser o 3º parâmetro de minloc (parâmetro +8)", falhas);
            }
        }});

    casos.push_back({"escopos aninhados e sombreamento", "validos/escopos.cm",
        [] {
            return lista({
                declaracao_variavel(TIPO_INT, "x", 2),
                declaracao_funcao(TIPO_VOID, "f", nullptr,
                    bloco(lista({declaracao_variavel(TIPO_INT, "x", 4)}), lista({
                        atribuicao(variavel("x", 5), constante(1, 5), 5),
                        bloco(lista({declaracao_variavel(TIPO_INT, "x", 6)}),
                              lista({atribuicao(variavel("x", 7), constante(2, 7), 7)}), 6),
                    }), 4),
                    3),
                declaracao_funcao(TIPO_VOID, "main", nullptr,
                    bloco(nullptr, lista({
                        atribuicao(variavel("x", 10), constante(3, 10), 10),
                        chamada("f", nullptr, 11),
                    }), 10),
                    9),
            });
        },
        {},
        [](const NoArvore* raiz, Falhas& falhas) {
            conferir_nivel(raiz, "x", 5, 1, falhas);   // o x local de f
            conferir_nivel(raiz, "x", 7, 2, falhas);   // o x do bloco interno
            conferir_nivel(raiz, "x", 10, 0, falhas);  // o x global, usado no main
        }});

    // ---------------- Declarações ----------------

    casos.push_back({"input.txt: variáveis não declaradas", "erros/gcd_sem_declaracoes.cm",
        buscar_exemplo("gcd_sem_declaracoes")->montar_arvore,
        {
            {11, "a variável 'x' não foi declarada"},
            {11, "a variável 'y' não foi declarada"},
        }, {}});

    casos.push_back({"não declarado é avisado uma vez por função", "erros/nao_declarados.cm",
        [] {
            return lista({
                declaracao_funcao(TIPO_VOID, "f", nullptr,
                    bloco(nullptr, lista({
                        atribuicao(variavel("y", 3), constante(1, 3), 3),
                        atribuicao(variavel("y", 4), operacao(Soma, variavel("y", 4), variavel("z", 4), 4), 4),
                    }), 3),
                    2),
                declaracao_funcao(TIPO_VOID, "main", nullptr,
                    bloco(nullptr, lista({atribuicao(variavel("y", 6), constante(2, 6), 6)}), 6),
                    5),
            });
        },
        {
            {3, "a variável 'y' não foi declarada"},
            {4, "a variável 'z' não foi declarada"},
            {6, "a variável 'y' não foi declarada"},
        }, {}});

    casos.push_back({"redeclarações no mesmo escopo", "erros/redeclaracoes.cm",
        [] {
            return lista({
                declaracao_variavel(TIPO_INT, "a", 2),
                declaracao_vetor(TIPO_INT, "a", 5, 3),
                declaracao_funcao(TIPO_INT, "input", nullptr, bloco(nullptr, lista({retorno(constante(1, 4), 4)}), 4), 4),
                declaracao_funcao(TIPO_INT, "f", lista({parametro(TIPO_INT, "p", 5)}),
                    bloco(lista({declaracao_variavel(TIPO_INT, "p", 5)}), lista({retorno(variavel("p", 5), 5)}), 5),
                    5),
                declaracao_funcao(TIPO_VOID, "main", nullptr,
                    bloco(lista({declaracao_variavel(TIPO_INT, "b", 7)}), lista({
                        bloco(lista({declaracao_variavel(TIPO_INT, "b", 8)}),
                              lista({atribuicao(variavel("b", 8), constante(1, 8), 8)}), 8),
                    }), 7),
                    6),
            });
        },
        {
            {3, "o nome 'a' já foi declarado neste escopo (como variável, na linha 2)"},
            {4, "o nome 'input' já foi declarado neste escopo (como função pré-definida)"},
            {5, "o nome 'p' já foi declarado neste escopo (como parâmetro, na linha 5)"},
        }, {}});

    casos.push_back({"declarações void e vetor de tamanho zero", "erros/declaracoes_void.cm",
        [] {
            return lista({
                declaracao_variavel(TIPO_VOID, "v", 2),
                declaracao_vetor(TIPO_VOID, "w", 3, 3),
                declaracao_vetor(TIPO_INT, "z", 0, 4),
                declaracao_funcao(TIPO_INT, "f", lista({parametro(TIPO_VOID, "p", 5)}),
                    bloco(nullptr, lista({retorno(variavel("p", 5), 5)}), 5), 5),
                declaracao_funcao(TIPO_VOID, "main", nullptr,
                    bloco(nullptr, lista({
                        atribuicao(variavel("v", 7), constante(1, 7), 7),
                        atribuicao(indexado("z", constante(0, 8), 8), constante(2, 8), 8),
                    }), 7),
                    6),
            });
        },
        {
            // Os usos de v, z e p mais abaixo não geram erro de novo (tipo Erro).
            {2, "a variável 'v' não pode ser do tipo void"},
            {3, "a variável 'w' não pode ser do tipo void"},
            {4, "o vetor 'z' deve ter tamanho maior que zero"},
            {5, "o parâmetro 'p' não pode ser do tipo void"},
        }, {}});

    // ---------------- Tipos ----------------

    casos.push_back({"tipos em expressões e condições", "erros/tipos.cm",
        [] {
            return lista({
                declaracao_vetor(TIPO_INT, "v", 4, 2),
                declaracao_funcao(TIPO_INT, "f", nullptr, bloco(nullptr, lista({retorno(constante(1, 3), 3)}), 3), 3),
                declaracao_funcao(TIPO_VOID, "main", nullptr,
                    bloco(lista({declaracao_variavel(TIPO_INT, "x", 5)}), lista({
                        atribuicao(variavel("x", 6), operacao(Soma, variavel("v", 6), constante(1, 6), 6), 6),
                        atribuicao(variavel("x", 7), operacao(Multiplicacao, constante(2, 7), variavel("v", 7), 7), 7),
                        atribuicao(variavel("x", 8), variavel("v", 8), 8),
                        atribuicao(variavel("x", 9), variavel("f", 9), 9),
                        atribuicao(variavel("x", 10), indexado("f", constante(1, 10), 10), 10),
                        atribuicao(variavel("x", 11), indexado("x", constante(1, 11), 11), 11),
                        atribuicao(variavel("x", 12), indexado("v", variavel("v", 12), 12), 12),
                        enquanto(chamada("output", lista({variavel("x", 13)}), 13),
                                 atribuicao(variavel("x", 13), constante(1, 13), 13), 13),
                        se(operacao(Menor, variavel("x", 14), constante(3, 14), 14),
                           atribuicao(variavel("x", 14),
                                      operacao(Subtracao,
                                               operacao(Soma, indexado("v", constante(2, 14), 14),
                                                        chamada("f", nullptr, 14), 14),
                                               indexado("v", variavel("x", 14), 14), 14),
                                      14),
                           nullptr, 14),
                    }), 5),
                    4),
            });
        },
        {
            {6, "o operando esquerdo de '+' deve ser int, mas é int[]"},
            {7, "o operando direito de '*' deve ser int, mas é int[]"},
            {8, "o valor atribuído a 'x' deve ser int, mas é int[]"},
            {9, "'f' é uma função e só pode ser usada numa chamada"},
            {10, "'f' é uma função e não pode ser indexada"},
            {11, "'x' não é um vetor e não pode ser indexado"},
            {12, "o índice do vetor 'v' deve ser int, mas é int[]"},
            {13, "a condição do while deve ser int, mas é void (a função 'output' não devolve valor)"},
        }, {}});

    // ---------------- Funções ----------------

    casos.push_back({"chamadas de função", "erros/chamadas.cm",
        [] {
            return lista({
                declaracao_funcao(TIPO_INT, "soma", lista({parametro(TIPO_INT, "a", 2), parametro(TIPO_INT, "b", 2)}),
                    bloco(nullptr, lista({retorno(operacao(Soma, variavel("a", 2), variavel("b", 2), 2), 2)}), 2),
                    2),
                declaracao_funcao(TIPO_VOID, "zera", lista({parametro_vetor(TIPO_INT, "v", 3)}),
                    bloco(nullptr, lista({atribuicao(indexado("v", constante(0, 3), 3), constante(0, 3), 3)}), 3),
                    3),
                declaracao_funcao(TIPO_VOID, "main", nullptr,
                    bloco(lista({declaracao_variavel(TIPO_INT, "x", 5), declaracao_vetor(TIPO_INT, "w", 2, 5)}), lista({
                        atribuicao(variavel("x", 6), chamada("soma", lista({constante(1, 6)}), 6), 6),
                        atribuicao(variavel("x", 7),
                                   chamada("soma", lista({constante(1, 7), constante(2, 7), constante(3, 7)}), 7), 7),
                        atribuicao(variavel("x", 8), chamada("soma", lista({variavel("w", 8), constante(2, 8)}), 8), 8),
                        chamada("zera", lista({variavel("x", 9)}), 9),
                        chamada("zera", lista({indexado("w", constante(0, 10), 10)}), 10),
                        chamada("zera", lista({variavel("w", 11)}), 11),
                        atribuicao(variavel("x", 12),
                                   chamada("soma", lista({chamada("soma", lista({constante(1, 12), constante(2, 12)}), 12),
                                                          variavel("x", 12)}), 12), 12),
                        chamada("x", lista({constante(1, 13)}), 13),
                        atribuicao(variavel("x", 14),
                                   chamada("naoexiste", lista({constante(1, 14), variavel("y", 14)}), 14), 14),
                        chamada("output", lista({chamada("zera", lista({variavel("w", 15)}), 15)}), 15),
                    }), 5),
                    4),
            });
        },
        {
            {6, "a função 'soma' espera 2 argumentos, mas recebeu 1"},
            {7, "a função 'soma' espera 2 argumentos, mas recebeu 3"},
            {8, "o 1º argumento de 'soma' deve ser int, mas é int[]"},
            {9, "o 1º argumento de 'zera' deve ser um vetor (int[]), mas é int"},
            {10, "o 1º argumento de 'zera' deve ser um vetor (int[]), mas é int"},
            {13, "'x' não pode ser chamado, pois não é uma função"},
            {14, "a função 'naoexiste' não foi declarada"},
            {14, "a variável 'y' não foi declarada"},
            {15, "o 1º argumento de 'output' deve ser int, mas é void (a função 'zera' não devolve valor)"},
        }, {}});

    casos.push_back({"return coerente com a função", "erros/retornos.cm",
        [] {
            return lista({
                declaracao_funcao(TIPO_VOID, "a", nullptr, bloco(nullptr, lista({retorno(constante(1, 2), 2)}), 2), 2),
                declaracao_funcao(TIPO_INT, "b", nullptr, bloco(nullptr, lista({retorno(nullptr, 3)}), 3), 3),
                declaracao_funcao(TIPO_INT, "c", nullptr,
                    bloco(nullptr, lista({retorno(chamada("output", lista({constante(1, 4)}), 4), 4)}), 4), 4),
                declaracao_funcao(TIPO_INT, "d", lista({parametro_vetor(TIPO_INT, "v", 5)}),
                    bloco(nullptr, lista({retorno(variavel("v", 5), 5)}), 5), 5),
                declaracao_funcao(TIPO_VOID, "e", nullptr, bloco(nullptr, lista({retorno(nullptr, 6)}), 6), 6),
                declaracao_funcao(TIPO_INT, "g", nullptr, bloco(nullptr, lista({retorno(constante(7, 7), 7)}), 7), 7),
                declaracao_funcao(TIPO_VOID, "main", nullptr, bloco(nullptr, nullptr, 8), 8),
            });
        },
        {
            {2, "a função 'a' é void e não pode retornar um valor"},
            {3, "a função 'b' retorna int, então o return precisa de um valor"},
            {4, "o valor retornado pela função 'c' deve ser int, mas é void"},
            {5, "o valor retornado pela função 'd' deve ser int, mas é int[]"},
        }, {}});

    // ---------------- main ----------------

    casos.push_back({"programa sem main", "erros/sem_main.cm",
        [] {
            return lista({
                declaracao_variavel(TIPO_INT, "x", 2),
                declaracao_funcao(TIPO_VOID, "f", nullptr,
                    bloco(nullptr, lista({atribuicao(variavel("x", 3), constante(1, 3), 3)}), 3), 3),
            });
        },
        {{0, "o programa não tem a função main"}}, {}});

    casos.push_back({"main fora do lugar", "erros/main_fora_do_lugar.cm",
        [] {
            return lista({
                declaracao_funcao(TIPO_VOID, "main", nullptr, bloco(nullptr, nullptr, 2), 2),
                declaracao_variavel(TIPO_INT, "x", 3),
            });
        },
        {{2, "a função main deve ser a última declaração do programa, mas há declarações depois dela (a última está na linha 3)"}},
        {}});

    casos.push_back({"main com assinatura errada", "erros/main_assinatura.cm",
        [] {
            return lista({
                declaracao_funcao(TIPO_INT, "main", lista({parametro(TIPO_INT, "a", 2)}),
                    bloco(nullptr, lista({retorno(variavel("a", 2), 2)}), 2), 2),
            });
        },
        {
            {2, "a função main deve ser declarada como void main(void), mas retorna int"},
            {2, "a função main deve ser declarada como void main(void), sem parâmetros"},
        }, {}});

    // ---------------- Todos os tipos juntos ----------------

    casos.push_back({"um erro de cada tipo", "erros/com_erros.cm", buscar_exemplo("com_erros")->montar_arvore,
        {
            {3, "o nome 'total' já foi declarado neste escopo"},
            {4, "a variável 'nada' não pode ser do tipo void"},
            {12, "a função 'soma' retorna int, então o return precisa de um valor"},
            {17, "a função 'mostra' é void e não pode retornar um valor"},
            {22, "a função 'soma' espera 2 argumentos, mas recebeu 1"},
            {23, "o 1º argumento de 'soma' deve ser um vetor (int[]), mas é int"},
            {24, "não é possível atribuir ao vetor 'v' inteiro"},
            {25, "o operando esquerdo de '+' deve ser int, mas é void"},
            {26, "a condição do if deve ser int, mas é int[]"},
            {27, "a variável 'y' não foi declarada"},
            {29, "'k' não pode ser chamado, pois não é uma função"},
            {30, "'k' não é um vetor e não pode ser indexado"},
        }, {}});

    return casos;
}

// ---- Execução ----

bool executar_caso(const CasoDeTeste& caso, bool mostrar_mensagens) {
    Falhas falhas;

    limpar_erros();
    std::ostringstream mensagens;
    definir_saida_de_erros(mensagens);  // guarda as mensagens em vez de imprimir

    const std::string caminho = std::string(PASTA_DOS_TESTES) + "/" + caso.arquivo;
    if (!carregar_codigo_fonte(caminho)) {
        falhas.push_back("não foi possível abrir " + caminho);
    }

    NoArvore* raiz = caso.montar_arvore();
    TabelaSimbolos tabela;
    analisar_semanticamente(raiz, tabela);

    // Compara os erros obtidos com os esperados, um a um e na ordem.
    const std::vector<Erro>& obtidos = erros_registrados();
    const std::vector<ErroEsperado>& esperados = caso.erros_esperados;
    if (obtidos.size() != esperados.size()) {
        falhas.push_back("esperava " + std::to_string(esperados.size()) + " erro(s), mas saíram " +
                         std::to_string(obtidos.size()));
    }
    for (size_t i = 0; i < obtidos.size() && i < esperados.size(); i++) {
        const bool linha_certa = obtidos[i].linha == esperados[i].linha;
        const bool mensagem_certa = obtidos[i].mensagem.find(esperados[i].trecho) != std::string::npos;
        if (!linha_certa || !mensagem_certa) {
            falhas.push_back("erro " + std::to_string(i + 1) + ": esperava linha " +
                             std::to_string(esperados[i].linha) + " com \"" + esperados[i].trecho +
                             "\", mas veio linha " + std::to_string(obtidos[i].linha) + ": \"" +
                             obtidos[i].mensagem + "\"");
        }
    }

    if (caso.conferir_anotacoes) {
        caso.conferir_anotacoes(raiz, falhas);
    }

    liberar_arvore(raiz);
    definir_saida_de_erros(std::cerr);

    const bool passou = falhas.empty();
    std::cout << (passou ? "[OK]      " : "[FALHOU]  ") << caso.nome << "  (" << caso.arquivo << ", "
              << obtidos.size() << " erro(s))\n";
    for (const std::string& falha : falhas) {
        std::cout << "          - " << falha << "\n";
    }
    if (mostrar_mensagens || !passou) {
        std::istringstream linhas(mensagens.str());
        std::string linha;
        while (std::getline(linhas, linha)) {
            std::cout << "          " << linha << "\n";
        }
    }
    return passou;
}

} // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    const bool mostrar_mensagens = argc > 1 && std::string(argv[1]) == "--mensagens";

    const std::vector<CasoDeTeste> casos = montar_casos();
    int aprovados = 0;
    for (const CasoDeTeste& caso : casos) {
        if (executar_caso(caso, mostrar_mensagens)) aprovados++;
    }

    std::cout << "\n" << aprovados << " de " << casos.size() << " casos passaram.\n";
    return aprovados == static_cast<int>(casos.size()) ? 0 : 1;
}
