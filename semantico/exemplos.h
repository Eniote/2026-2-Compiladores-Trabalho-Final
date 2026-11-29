#ifndef SEMANTICO_EXEMPLOS_H
#define SEMANTICO_EXEMPLOS_H

#include <string>
#include <vector>

#include "arvore.h"

// Programas C- com o código-fonte e a árvore montada à mão, no lugar do parser.
// O código-fonte fica junto para as mensagens de erro mostrarem a linha.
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
