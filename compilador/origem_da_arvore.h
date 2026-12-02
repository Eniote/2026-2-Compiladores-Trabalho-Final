#ifndef COMPILADOR_ORIGEM_DA_ARVORE_H
#define COMPILADOR_ORIGEM_DA_ARVORE_H

#include <string>

#include "arvore.h"

// Ponto de encaixe do parser: o único lugar que sabe de onde vem a árvore.
// Hoje: a árvore montada à mão, escolhida pelo nome do .cm (gcd.cm -> validos/gcd.cm).
// Com o parser ligado: obter_arvore abre o arquivo, chama yyparse() e devolve a raiz, e localizar_fonte
// devolve o próprio argumento (ver INTEGRACAO_PARSER.md). O main.cpp não muda.

// Caminho do .cm; enquanto o parser não está ligado, aceita também só o nome ("gcd").
std::string localizar_fonte(const std::string& argumento);

// Raiz da árvore; sem árvore para o programa, reporta um erro sintático e devolve nullptr.
NoArvore* obter_arvore(const std::string& caminho_do_fonte);

#endif // COMPILADOR_ORIGEM_DA_ARVORE_H
