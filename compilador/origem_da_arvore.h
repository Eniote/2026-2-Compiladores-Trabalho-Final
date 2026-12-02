#ifndef COMPILADOR_ORIGEM_DA_ARVORE_H
#define COMPILADOR_ORIGEM_DA_ARVORE_H

#include <string>

#include "arvore.h"

// Ponto de encaixe do parser: a única parte do compilador que sabe de onde vem a árvore.
//
// Hoje o parser ainda não está ligado, então a árvore é uma das montadas à mão (arvores_semantico.cpp
// e arvores_gerador.cpp), escolhida pelo nome do arquivo: .../gcd.cm usa a árvore de validos/gcd.cm.
// Quando o parser estiver pronto, obter_arvore passa a ser só:
//
//     yyin = fopen(caminho_do_fonte.c_str(), "r");
//     yyparse();      // os erros léxicos e sintáticos vão para o reportar_erro do erros.h
//     fclose(yyin);
//     return raiz;    // a raiz que a ação da regra program guardou
//
// e localizar_fonte passa a devolver o próprio argumento. O main.cpp não muda.

// Caminho do .cm a compilar. Enquanto o parser não está ligado, aceita também só o nome
// de um programa que tem árvore montada à mão (ex.: "gcd").
std::string localizar_fonte(const std::string& argumento);

// Raiz da árvore do programa. Sem árvore para ele, reporta um erro sintático e devolve nullptr.
NoArvore* obter_arvore(const std::string& caminho_do_fonte);

#endif // COMPILADOR_ORIGEM_DA_ARVORE_H
