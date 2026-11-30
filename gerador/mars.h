#ifndef GERADOR_MARS_H
#define GERADOR_MARS_H

#include <string>

// Execução do assembly gerado no simulador MARS (gerador/ferramentas/Mars4_5.jar), pela linha de comando.

// Caminho do jar do MARS que está no repositório.
std::string caminho_do_mars();

// true se o comando "java" existe e o jar do MARS foi encontrado.
bool mars_disponivel();

// Roda o .asm no MARS. Sem arquivo de entrada/saída, usa o teclado e o terminal.
// Devolve o código de saída: 0 = terminou bem, 1 = erro em tempo de execução, outro = falha ao rodar o MARS.
int executar_no_mars(const std::string& caminho_asm, const std::string& arquivo_entrada = "",
                     const std::string& arquivo_saida = "");

#endif // GERADOR_MARS_H
