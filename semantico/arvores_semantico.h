#ifndef SEMANTICO_ARVORES_SEMANTICO_H
#define SEMANTICO_ARVORES_SEMANTICO_H

#include <string>
#include <vector>

#include "arvore.h"

// Árvores montadas à mão dos programas de semantico/testes, no lugar do parser.
// Ficam fora do testes.cpp para o compilador também poder usá-las enquanto o parser não está ligado.

struct ArvoreMontada {
    std::string arquivo;   // o .cm que a árvore representa, relativo à pasta de testes da etapa
    NoArvore* (*montar)();
};

const std::vector<ArvoreMontada>& arvores_do_semantico();

// nullptr se o arquivo não estiver na lista.
const ArvoreMontada* buscar_arvore_montada(const std::vector<ArvoreMontada>& arvores, const std::string& arquivo);

#endif // SEMANTICO_ARVORES_SEMANTICO_H
