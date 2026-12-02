#ifndef COMPILADOR_EXECUCAO_H
#define COMPILADOR_EXECUCAO_H

#include <string>

// Execução do .asm gerado no MARS, com a saída do programa no terminal.
// Sem arquivo de entrada, o input() lê do teclado. Os erros em tempo de execução são reportados pelo erros.h
// (etapa Execução, com a linha do C-). Devolve true se o programa terminou sem erro.
bool executar_programa(const std::string& caminho_asm, const std::string& arquivo_de_entrada);

#endif // COMPILADOR_EXECUCAO_H
