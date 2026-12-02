#ifndef SEMANTICO_ANALISADOR_SEMANTICO_H
#define SEMANTICO_ANALISADOR_SEMANTICO_H

#include "arvore.h"
#include "tabela_simbolos.h"

// Uma passada pela árvore: declara na descida e busca cada uso nos escopos visíveis naquele ponto.
// Anota no->simbolo e no->tipo. Devolve true se não houve erro semântico.
bool analisar_semanticamente(NoArvore* raiz, TabelaSimbolos& tabela);

#endif // SEMANTICO_ANALISADOR_SEMANTICO_H
