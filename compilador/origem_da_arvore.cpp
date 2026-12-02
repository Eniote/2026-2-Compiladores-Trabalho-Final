#include "origem_da_arvore.h"

#include <cstdio>

#include "sintatico.h"

NoArvore* obter_arvore(const std::string& caminho_do_fonte) {
    FILE* arquivo = std::fopen(caminho_do_fonte.c_str(), "r");
    if (arquivo == nullptr) return nullptr;  // o main.cpp já confere antes se o arquivo abre
    NoArvore* raiz = analisar_sintaticamente(arquivo);
    std::fclose(arquivo);
    return raiz;
}
