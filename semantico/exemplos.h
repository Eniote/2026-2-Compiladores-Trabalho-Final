#ifndef SEMANTICO_EXEMPLOS_H
#define SEMANTICO_EXEMPLOS_H

#include <string>
#include <vector>

#include "arvore.h"

// Programas de exemplo: o código-fonte (para as mensagens mostrarem a linha) e a árvore montada à mão.
struct ProgramaDeExemplo {
    std::string nome;          // usado na linha de comando: semantico <nome>
    std::string descricao;
    std::string codigo_fonte;  // o texto C- que a árvore representa
    NoArvore* (*montar_arvore)();
};

const std::vector<ProgramaDeExemplo>& programas_de_exemplo();

// nullptr se não existir um exemplo com esse nome.
const ProgramaDeExemplo* buscar_exemplo(const std::string& nome);

#endif // SEMANTICO_EXEMPLOS_H
