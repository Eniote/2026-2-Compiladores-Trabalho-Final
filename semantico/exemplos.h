#ifndef SEMANTICO_EXEMPLOS_H
#define SEMANTICO_EXEMPLOS_H

#include <string>
#include <vector>

#include "arvore.h"

// Programas C- de exemplo, cada um com o código-fonte e a árvore que o parser
// geraria para ele (montada à mão com montar_arvore.h).
//
// Servem para executar o semântico enquanto o parser não devolve a árvore.
// O código-fonte é guardado junto para que as mensagens de erro mostrem a
// linha do programa, exatamente como vai acontecer com um arquivo .cm.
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
