#ifndef WITH_LEXER_SINTATICO_H
#define WITH_LEXER_SINTATICO_H

#include <cstdio>

#include "arvore.h"

// Lê um programa C- do arquivo e devolve a raiz da árvore (a lista de declarações), no formato
// do contrato (semantico/arvore.h). Devolve nullptr se houver erro de sintaxe.
NoArvore* analisar_sintaticamente(FILE* arquivo);

#endif // WITH_LEXER_SINTATICO_H
