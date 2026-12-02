#ifndef COMPILADOR_EXECUCAO_H
#define COMPILADOR_EXECUCAO_H

#include <string>

// Roda o .asm no MARS (input() do teclado ou do arquivo); os erros de execução vão para o erros.h.
// Devolve true se o programa terminou sem erro.
bool executar_programa(const std::string& caminho_asm, const std::string& arquivo_de_entrada);

#endif // COMPILADOR_EXECUCAO_H
