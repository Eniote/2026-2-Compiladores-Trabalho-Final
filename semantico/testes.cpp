// Testes do semântico: cada caso tem um .cm, a árvore montada à mão e os erros esperados (linha + trecho).
// Alguns casos também conferem a árvore anotada (escopo de cada uso e posições de memória).
// Uso: testes_semantico [--mensagens]

#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "analisador_semantico.h"
#include "arvores_semantico.h"
#include "erros.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

struct ErroEsperado {
    int linha;
    std::string trecho;  // pedaço que precisa aparecer na mensagem
};

// Lista de problemas encontrados num caso de teste.
using Falhas = std::vector<std::string>;

struct CasoDeTeste {
    std::string nome;
    std::string arquivo;  // relativo a semantico/testes; a árvore vem de arvores_do_semantico()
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

    casos.push_back({"gcd do apêndice A", "validos/gcd.cm", {}, {}});

    casos.push_back({"ordenação do apêndice A", "validos/ordenacao.cm", {},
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

    casos.push_back({"escopos aninhados e sombreamento", "validos/escopos.cm", {},
        [](const NoArvore* raiz, Falhas& falhas) {
            conferir_nivel(raiz, "x", 5, 1, falhas);   // o x local de f
            conferir_nivel(raiz, "x", 7, 2, falhas);   // o x do bloco interno
            conferir_nivel(raiz, "x", 10, 0, falhas);  // o x global, usado no main
        }});

    // ---------------- Declarações ----------------

    casos.push_back({"input.txt: variáveis não declaradas", "erros/gcd_sem_declaracoes.cm",
        {
            {11, "a variável 'x' não foi declarada"},
            {11, "a variável 'y' não foi declarada"},
        }, {}});

    casos.push_back({"não declarado é avisado uma vez por função", "erros/nao_declarados.cm",
        {
            {3, "a variável 'y' não foi declarada"},
            {4, "a variável 'z' não foi declarada"},
            {6, "a variável 'y' não foi declarada"},
        }, {}});

    casos.push_back({"redeclarações no mesmo escopo", "erros/redeclaracoes.cm",
        {
            {3, "o nome 'a' já foi declarado neste escopo (como variável, na linha 2)"},
            {4, "o nome 'input' já foi declarado neste escopo (como função pré-definida)"},
            {5, "o nome 'p' já foi declarado neste escopo (como parâmetro, na linha 5)"},
        }, {}});

    casos.push_back({"declarações void e vetor de tamanho zero", "erros/declaracoes_void.cm",
        {
            // Os usos de v, z e p mais abaixo não geram erro de novo (tipo Erro).
            {2, "a variável 'v' não pode ser do tipo void"},
            {3, "a variável 'w' não pode ser do tipo void"},
            {4, "o vetor 'z' deve ter tamanho maior que zero"},
            {5, "o parâmetro 'p' não pode ser do tipo void"},
        }, {}});

    // ---------------- Tipos ----------------

    casos.push_back({"tipos em expressões e condições", "erros/tipos.cm",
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
        {
            {2, "a função 'a' é void e não pode retornar um valor"},
            {3, "a função 'b' retorna int, então o return precisa de um valor"},
            {4, "o valor retornado pela função 'c' deve ser int, mas é void"},
            {5, "o valor retornado pela função 'd' deve ser int, mas é int[]"},
        }, {}});

    // ---------------- main ----------------

    casos.push_back({"programa sem main", "erros/sem_main.cm",
        {{0, "o programa não tem a função main"}}, {}});

    casos.push_back({"main fora do lugar", "erros/main_fora_do_lugar.cm",
        {{2, "a função main deve ser a última declaração do programa, mas há declarações depois dela (a última está na linha 3)"}},
        {}});

    casos.push_back({"main com assinatura errada", "erros/main_assinatura.cm",
        {
            {2, "a função main deve ser declarada como void main(void), mas retorna int"},
            {2, "a função main deve ser declarada como void main(void), sem parâmetros"},
        }, {}});

    // ---------------- Todos os tipos juntos ----------------

    casos.push_back({"um erro de cada tipo", "erros/com_erros.cm",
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

    const ArvoreMontada* arvore = buscar_arvore_montada(arvores_do_semantico(), caso.arquivo);
    if (arvore == nullptr) {
        falhas.push_back("não há árvore montada para " + caso.arquivo);
    }
    NoArvore* raiz = arvore != nullptr ? arvore->montar() : nullptr;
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
