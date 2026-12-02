#ifndef SEMANTICO_COMPILADOR_H
#define SEMANTICO_COMPILADOR_H

#include <ostream>

#include "arvore.h"
#include "tabela_simbolos.h"

// Fluxo depois do parse: semântico, relatório de erros e decisão de gerar código.
// Se o léxico ou o sintático reportaram erro, a árvore pode estar incompleta e o semântico não roda.

struct OpcoesDoCompilador {
    bool mostrar_tabela = false;  // imprime a tabela de símbolos
    bool mostrar_arvore = false;  // imprime a árvore com os tipos e os símbolos anotados
    bool mostrar_relatorio = true;  // títulos e resultado; o executável compilador mostra o seu próprio resumo
};

// Roda o semântico e mostra o relatório; devolve true se pode seguir para a geração de código.
// A tabela é de quem chama, porque a árvore anotada aponta para ela.
bool compilar(NoArvore* raiz, TabelaSimbolos& tabela, const OpcoesDoCompilador& opcoes, std::ostream& saida);

#endif // SEMANTICO_COMPILADOR_H
