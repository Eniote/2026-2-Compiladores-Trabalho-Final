#ifndef SEMANTICO_MONTAR_ARVORE_H
#define SEMANTICO_MONTAR_ARVORE_H

#include <initializer_list>
#include <string>

#include "arvore.h"

// Funções para montar árvores à mão no formato do contrato, no lugar do parser.
// Ex.: "x = 1;" na linha 7 é atribuicao(variavel("x", 7), constante(1, 7), 7).

// Encadeia os nós como irmãos (lista de declarações, comandos, argumentos...).
NoArvore* lista(std::initializer_list<NoArvore*> nos);

// Declarações
NoArvore* declaracao_variavel(TipoDado tipo, const std::string& nome, int linha);
NoArvore* declaracao_vetor(TipoDado tipo, const std::string& nome, int tamanho, int linha);
NoArvore* declaracao_funcao(TipoDado retorno, const std::string& nome, NoArvore* parametros,
                            NoArvore* corpo, int linha);
NoArvore* parametro(TipoDado tipo, const std::string& nome, int linha);
NoArvore* parametro_vetor(TipoDado tipo, const std::string& nome, int linha);

// Comandos
NoArvore* bloco(NoArvore* declaracoes, NoArvore* comandos, int linha);
NoArvore* se(NoArvore* condicao, NoArvore* entao, NoArvore* senao, int linha);
NoArvore* enquanto(NoArvore* condicao, NoArvore* corpo, int linha);
NoArvore* retorno(NoArvore* valor, int linha);

// Expressões
NoArvore* atribuicao(NoArvore* destino, NoArvore* valor, int linha);
NoArvore* operacao(Operador operador, NoArvore* esquerdo, NoArvore* direito, int linha);
NoArvore* constante(int valor, int linha);
NoArvore* variavel(const std::string& nome, int linha);
NoArvore* indexado(const std::string& nome, NoArvore* indice, int linha);
NoArvore* chamada(const std::string& nome, NoArvore* argumentos, int linha);

#endif // SEMANTICO_MONTAR_ARVORE_H
