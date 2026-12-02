#ifndef COMPILADOR_ORIGEM_DA_ARVORE_H
#define COMPILADOR_ORIGEM_DA_ARVORE_H

#include <string>

#include "arvore.h"

// A única parte do compilador que sabe de onde vem a árvore: o léxico e o sintático de with_lexer/,
// que leem o .cm e montam a árvore do contrato. Os erros deles vão para o reportar_erro do erros.h.

// Raiz da árvore do programa; nullptr se houve erro de sintaxe.
NoArvore* obter_arvore(const std::string& caminho_do_fonte);

#endif // COMPILADOR_ORIGEM_DA_ARVORE_H
