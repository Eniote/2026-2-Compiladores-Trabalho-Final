#ifndef SEMANTICO_COMPILADOR_H
#define SEMANTICO_COMPILADOR_H

#include <ostream>

#include "arvore.h"
#include "tabela_simbolos.h"

// Fluxo do compilador a partir da árvore entregue pelo parser:
//
//   léxico -> sintático -> [ semântico -> relatório de erros ] -> geração de código
//                          \______________ compilar() _______/
//
// O léxico e o sintático reportam os seus erros no mesmo módulo (erros.h).
// Se algum deles falhou, a árvore pode estar incompleta e o semântico não roda.

struct OpcoesDoCompilador {
    bool mostrar_tabela = false;  // imprime a tabela de símbolos
    bool mostrar_arvore = false;  // imprime a árvore com os tipos e os símbolos anotados
};

// Executa a análise semântica sobre a raiz e mostra o relatório.
// A tabela pertence a quem chama, porque a árvore anotada aponta para os
// símbolos dela e a geração de código vai precisar dos dois.
// Devolve true se não houve erro em nenhuma etapa, ou seja, se o programa
// pode seguir para a geração de código.
bool compilar(NoArvore* raiz, TabelaSimbolos& tabela, const OpcoesDoCompilador& opcoes, std::ostream& saida);

#endif // SEMANTICO_COMPILADOR_H
