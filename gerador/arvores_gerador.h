#ifndef GERADOR_ARVORES_GERADOR_H
#define GERADOR_ARVORES_GERADOR_H

#include <vector>

#include "arvores_semantico.h"

// Árvores montadas à mão dos .cm de gerador/testes (usadas pelos testes; o testes_sintatico compara com as do parser).
const std::vector<ArvoreMontada>& arvores_do_gerador();

#endif // GERADOR_ARVORES_GERADOR_H
