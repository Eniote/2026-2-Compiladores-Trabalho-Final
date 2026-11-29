#ifndef SEMANTICO_ANALISADOR_SEMANTICO_H
#define SEMANTICO_ANALISADOR_SEMANTICO_H

#include "arvore.h"
#include "tabela_simbolos.h"

// Analisador semântico do C-.
//
// Percorre a árvore UMA VEZ, da primeira declaração até a última:
//   - na descida, cada declaração é inserida na tabela de símbolos, e cada
//     bloco { } abre um escopo que é fechado quando o bloco termina;
//   - cada uso de nome é procurado na tabela naquele momento, quando a pilha
//     de escopos mostra exatamente os nomes visíveis naquele ponto do programa.
//
// O resultado fica anotado na própria árvore (a "etiqueta" de cada nó):
//   - no->simbolo: a entrada da tabela (escopo e posição de memória);
//   - no->tipo:    o tipo de cada expressão.
// A geração de código usa essas anotações sem precisar refazer as buscas.
//
// Os erros são reportados pelo módulo de erros (erros.h) e não interrompem a
// análise. Devolve true se não houve nenhum erro semântico.
bool analisar_semanticamente(NoArvore* raiz, TabelaSimbolos& tabela);

#endif // SEMANTICO_ANALISADOR_SEMANTICO_H
