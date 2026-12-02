#ifndef GERADOR_MARS_H
#define GERADOR_MARS_H

#include <functional>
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

// Como executar_no_mars, mas entrega cada linha que o programa escreve (sem o \n) a ao_ler_linha,
// assim que ela sai. O compilador usa para reconhecer as mensagens de erro em tempo de execução.
int executar_no_mars_linha_a_linha(const std::string& caminho_asm, const std::string& arquivo_entrada,
                                   const std::function<void(const std::string&)>& ao_ler_linha);

#endif // GERADOR_MARS_H
