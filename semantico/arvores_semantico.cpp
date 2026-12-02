#include "arvores_semantico.h"

#include "exemplos.h"
#include "montar_arvore.h"

namespace {

constexpr TipoDado TIPO_INT = TipoDado::Inteiro;
constexpr TipoDado TIPO_VOID = TipoDado::Void;
using enum Operador;

// ---------------- Programas válidos ----------------

NoArvore* arvore_escopos() {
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
}

// ---------------- Declarações ----------------

NoArvore* arvore_nao_declarados() {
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
}

NoArvore* arvore_redeclaracoes() {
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
}

NoArvore* arvore_declaracoes_void() {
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
}

// ---------------- Tipos ----------------

NoArvore* arvore_tipos() {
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
}

// ---------------- Funções ----------------

NoArvore* arvore_chamadas() {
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
}

NoArvore* arvore_retornos() {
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
}

// ---------------- main ----------------

NoArvore* arvore_sem_main() {
    return lista({
        declaracao_variavel(TIPO_INT, "x", 2),
        declaracao_funcao(TIPO_VOID, "f", nullptr,
            bloco(nullptr, lista({atribuicao(variavel("x", 3), constante(1, 3), 3)}), 3), 3),
    });
}

NoArvore* arvore_main_fora_do_lugar() {
    return lista({
        declaracao_funcao(TIPO_VOID, "main", nullptr, bloco(nullptr, nullptr, 2), 2),
        declaracao_variavel(TIPO_INT, "x", 3),
    });
}

NoArvore* arvore_main_assinatura() {
    return lista({
        declaracao_funcao(TIPO_INT, "main", lista({parametro(TIPO_INT, "a", 2)}),
            bloco(nullptr, lista({retorno(variavel("a", 2), 2)}), 2), 2),
    });
}

} // namespace

const std::vector<ArvoreMontada>& arvores_do_semantico() {
    // Os programas que também são exemplos do executável semantico reaproveitam a árvore de exemplos.cpp.
    static const std::vector<ArvoreMontada> arvores = {
        {"validos/gcd.cm", buscar_exemplo("gcd")->montar_arvore},
        {"validos/ordenacao.cm", buscar_exemplo("ordenacao")->montar_arvore},
        {"validos/escopos.cm", arvore_escopos},
        {"erros/gcd_sem_declaracoes.cm", buscar_exemplo("gcd_sem_declaracoes")->montar_arvore},
        {"erros/nao_declarados.cm", arvore_nao_declarados},
        {"erros/redeclaracoes.cm", arvore_redeclaracoes},
        {"erros/declaracoes_void.cm", arvore_declaracoes_void},
        {"erros/tipos.cm", arvore_tipos},
        {"erros/chamadas.cm", arvore_chamadas},
        {"erros/retornos.cm", arvore_retornos},
        {"erros/sem_main.cm", arvore_sem_main},
        {"erros/main_fora_do_lugar.cm", arvore_main_fora_do_lugar},
        {"erros/main_assinatura.cm", arvore_main_assinatura},
        {"erros/com_erros.cm", buscar_exemplo("com_erros")->montar_arvore},
    };
    return arvores;
}

const ArvoreMontada* buscar_arvore_montada(const std::vector<ArvoreMontada>& arvores, const std::string& arquivo) {
    for (const ArvoreMontada& arvore : arvores) {
        if (arvore.arquivo == arquivo) return &arvore;
    }
    return nullptr;
}
