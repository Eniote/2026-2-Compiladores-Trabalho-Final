#include "execucao.h"

#include <iostream>

#include "mars.h"

bool executar_programa(const std::string& caminho_asm, const std::string& arquivo_de_entrada) {
    if (!mars_disponivel()) {
        std::cerr << "Não foi possível executar: é preciso ter o Java instalado e o arquivo "
                  << caminho_do_mars() << ".\n";
        return false;
    }
    // O próprio programa MIPS escreve a mensagem dos erros em tempo de execução e termina com código 1.
    if (executar_no_mars(caminho_asm, arquivo_de_entrada) != 0) {
        std::cerr << "\nO programa terminou com erro em tempo de execução.\n";
        return false;
    }
    return true;
}
