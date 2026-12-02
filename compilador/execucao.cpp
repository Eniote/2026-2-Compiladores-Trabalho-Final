#include "execucao.h"

#include <charconv>
#include <format>
#include <iostream>

#include "erros.h"
#include "mars.h"

namespace {

// O programa MIPS escreve os erros em tempo de execução assim (gerar_rotinas_de_erro, no gerador_mips.cpp):
//   Erro na linha 4: tentativa de dividir por zero
//   Erro na linha 5: acesso a v[4], fora dos limites do vetor (de 0 a 3)
// O .asm continua escrevendo essa frase, para ser legível também quando roda direto no MARS.
const std::string INICIO_DO_ERRO = "Erro na linha ";

// O que marcar na linha do C-: o "/" da divisão, ou o nome do vetor com o "[".
std::string trecho_do_erro(const std::string& mensagem) {
    if (mensagem.find("dividir por zero") != std::string::npos) return "/";

    const std::string acesso = "acesso a ";
    const size_t colchete = mensagem.find('[');
    if (mensagem.starts_with(acesso) && colchete != std::string::npos) {
        return mensagem.substr(acesso.size(), colchete - acesso.size()) + "[";
    }
    return "";
}

// Se a linha é uma mensagem de erro do programa, reporta pelo erros.h, com a linha do C-, e devolve true.
bool reportar_se_for_erro(const std::string& linha) {
    if (!linha.starts_with(INICIO_DO_ERRO)) return false;
    const size_t dois_pontos = linha.find(": ", INICIO_DO_ERRO.size());
    if (dois_pontos == std::string::npos) return false;

    int linha_do_c = 0;
    const char* inicio = linha.data() + INICIO_DO_ERRO.size();
    const char* fim = linha.data() + dois_pontos;
    if (std::from_chars(inicio, fim, linha_do_c).ptr != fim) return false;

    const std::string mensagem = linha.substr(dois_pontos + 2);
    reportar_erro(Etapa::Execucao, linha_do_c, mensagem, trecho_do_erro(mensagem));
    return true;
}

} // namespace

bool executar_programa(const std::string& caminho_asm, const std::string& arquivo_de_entrada) {
    if (!mars_disponivel()) {
        reportar_erro(Etapa::Execucao, 0, std::format(
            "não foi possível executar: é preciso ter o Java instalado e o arquivo {}", caminho_do_mars()));
        return false;
    }

    const int codigo = executar_no_mars_linha_a_linha(caminho_asm, arquivo_de_entrada, [](const std::string& linha) {
        // O output() nunca escreve linha vazia; a que aparece é a que o MARS acrescenta ao terminar.
        if (linha.empty() || reportar_se_for_erro(linha)) return;
        std::cout << linha << std::endl;  // std::endl: cada linha aparece assim que o programa a escreve
    });
    if (codigo == 0) return true;

    // Código diferente de 0 sem mensagem do programa: o problema foi no próprio MARS.
    if (quantidade_de_erros(Etapa::Execucao) == 0) {
        reportar_erro(Etapa::Execucao, 0, std::format("o MARS terminou com o código {}", codigo));
    }
    return false;
}
