#ifndef SEMANTICO_ANALISADOR_SEMANTICO_H
#define SEMANTICO_ANALISADOR_SEMANTICO_H

#include "arvore.h"
#include "tabela_simbolos.h"

// Percorre a árvore uma vez: insere as declarações na descida e busca cada uso na pilha de escopos daquele ponto.
// Anota no->simbolo e no->tipo para a geração de código. Devolve true se não houve erro semântico.
bool analisar_semanticamente(NoArvore* raiz, TabelaSimbolos& tabela);

#endif // SEMANTICO_ANALISADOR_SEMANTICO_H
