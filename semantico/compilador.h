#ifndef SEMANTICO_COMPILADOR_H
#define SEMANTICO_COMPILADOR_H

#include <ostream>

#include "arvore.h"
#include "tabela_simbolos.h"

// Fluxo depois do parse: semântico e relatório. Com erro léxico ou sintático, o semântico não roda.

struct OpcoesDoCompilador {
    bool mostrar_tabela = false;  // imprime a tabela de símbolos
    bool mostrar_arvore = false;  // imprime a árvore com os tipos e os símbolos anotados
    bool mostrar_relatorio = true;  // títulos e resultado (o compilador mostra o seu próprio resumo)
};

// Devolve true se pode gerar código. A tabela é de quem chama: a árvore anotada aponta para ela.
bool compilar(NoArvore* raiz, TabelaSimbolos& tabela, const OpcoesDoCompilador& opcoes, std::ostream& saida);

#endif // SEMANTICO_COMPILADOR_H
