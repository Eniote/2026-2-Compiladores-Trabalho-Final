#ifndef GERADOR_GERADOR_MIPS_H
#define GERADOR_GERADOR_MIPS_H

#include <string>

#include "arvore.h"

// Gera o assembly MIPS (para o MARS) a partir da árvore já anotada pelo semântico.
// Só deve ser chamada se compilar() não encontrou erros. Devolve false se o arquivo não pôde ser gravado.
// Se quantidade_de_instrucoes não for nullptr, recebe quantas instruções foram escritas (pseudo-instruções contam uma).
bool gerar_codigo(const NoArvore* raiz, const std::string& caminho_saida, int* quantidade_de_instrucoes = nullptr);

#endif // GERADOR_GERADOR_MIPS_H
