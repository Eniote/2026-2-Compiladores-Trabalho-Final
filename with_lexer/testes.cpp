// Testes do parser: para cada .cm de semantico/testes e gerador/testes, a árvore que o parser monta
// tem de ser igual, nó a nó e com as mesmas linhas, à árvore montada à mão para o mesmo programa.
// Uso: testes_sintatico

#include <cstdio>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "arvores_gerador.h"
#include "arvores_semantico.h"
#include "erros.h"
#include "sintatico.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

// O nó como o imprimir_arvore o mostra, sem os filhos: "Chamada gcd( )  (linha 7)".
std::string descrever(const NoArvore* no) {
    if (no == nullptr) return "nada";
    NoArvore sozinho = *no;
    sozinho.filho[0] = sozinho.filho[1] = sozinho.filho[2] = nullptr;
    sozinho.irmao = nullptr;
    std::ostringstream texto;
    imprimir_arvore(&sozinho, texto);
    std::string linha = texto.str();
    if (!linha.empty() && linha.back() == '\n') linha.pop_back();
    return linha;
}

// Compara os campos que o parser preenche (os do semântico ainda estão vazios).
bool nos_iguais(const NoArvore* a, const NoArvore* b) {
    return a->tipo_no == b->tipo_no && a->declaracao == b->declaracao && a->comando == b->comando &&
           a->expressao == b->expressao && a->linha == b->linha && a->nome == b->nome &&
           a->valor == b->valor && a->operador == b->operador && a->tipo_declarado == b->tipo_declarado;
}

// Percorre as duas árvores juntas; na primeira diferença, explica onde ela está e para.
bool comparar(const NoArvore* do_parser, const NoArvore* a_mao, const std::string& dentro_de,
              std::string& diferenca) {
    while (do_parser != nullptr || a_mao != nullptr) {
        if (do_parser == nullptr || a_mao == nullptr || !nos_iguais(do_parser, a_mao)) {
            diferenca = "em " + dentro_de + ": o parser montou '" + descrever(do_parser) +
                        "', a árvore à mão tem '" + descrever(a_mao) + "'";
            return false;
        }
        for (int i = 0; i < MAX_FILHOS; i++) {
            if (!comparar(do_parser->filho[i], a_mao->filho[i], "'" + descrever(a_mao) + "'", diferenca)) {
                return false;
            }
        }
        do_parser = do_parser->irmao;
        a_mao = a_mao->irmao;
    }
    return true;
}

bool testar(const std::string& pasta, const ArvoreMontada& arvore) {
    const std::string caminho = pasta + "/" + arvore.arquivo;
    limpar_erros();
    carregar_codigo_fonte(caminho);  // se o parser acusar erro, a mensagem mostra a linha

    std::string diferenca;
    FILE* arquivo = std::fopen(caminho.c_str(), "r");
    NoArvore* do_parser = nullptr;
    if (arquivo == nullptr) {
        diferenca = "não foi possível abrir " + caminho;
    } else {
        do_parser = analisar_sintaticamente(arquivo);
        std::fclose(arquivo);
    }
    NoArvore* a_mao = arvore.montar();

    bool passou = arquivo != nullptr && quantidade_de_erros() == 0;
    if (passou) {
        passou = comparar(do_parser, a_mao, "o programa", diferenca);
    } else if (diferenca.empty()) {
        diferenca = "o parser acusou erro num programa sem erros de sintaxe";
    }

    std::cout << (passou ? "[OK]      " : "[FALHOU]  ") << arvore.arquivo << "\n";
    if (!passou) std::cout << "          - " << diferenca << "\n";

    liberar_arvore(do_parser);
    liberar_arvore(a_mao);
    return passou;
}

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    int total = 0;
    int aprovados = 0;
    for (const ArvoreMontada& arvore : arvores_do_semantico()) {
        total++;
        if (testar(PASTA_TESTES_SEMANTICO, arvore)) aprovados++;
    }
    for (const ArvoreMontada& arvore : arvores_do_gerador()) {
        total++;
        if (testar(PASTA_TESTES_GERADOR, arvore)) aprovados++;
    }

    std::cout << "\n" << aprovados << " de " << total << " casos passaram.\n";
    return aprovados == total ? 0 : 1;
}
