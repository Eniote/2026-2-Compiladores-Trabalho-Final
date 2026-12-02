#ifndef GERADOR_GERADOR_MIPS_H
#define GERADOR_GERADOR_MIPS_H

#include <string>

#include "arvore.h"

// Gera o .asm (MARS) da árvore anotada; só chamar se compilar() não achou erros.
// Devolve false se não conseguiu gravar. quantidade_de_instrucoes, se passada, recebe quantas foram escritas.
bool gerar_codigo(const NoArvore* raiz, const std::string& caminho_saida, int* quantidade_de_instrucoes = nullptr);

#endif // GERADOR_GERADOR_MIPS_H
