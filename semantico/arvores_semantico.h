#ifndef SEMANTICO_ARVORES_SEMANTICO_H
#define SEMANTICO_ARVORES_SEMANTICO_H

#include <string>
#include <vector>

#include "arvore.h"

// Árvores montadas à mão dos .cm de semantico/testes (usadas pelos testes; o testes_sintatico compara com as do parser).

struct ArvoreMontada {
    std::string arquivo;   // o .cm que a árvore representa, relativo à pasta de testes da etapa
    NoArvore* (*montar)();
};

const std::vector<ArvoreMontada>& arvores_do_semantico();

// nullptr se o arquivo não estiver na lista.
const ArvoreMontada* buscar_arvore_montada(const std::vector<ArvoreMontada>& arvores, const std::string& arquivo);

#endif // SEMANTICO_ARVORES_SEMANTICO_H
