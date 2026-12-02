#include "mars.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>

#ifndef _WIN32
#include <sys/wait.h>
#endif

namespace {

#ifdef _WIN32
const std::string DESCARTAR_SAIDA = " >nul 2>&1";
#else
const std::string DESCARTAR_SAIDA = " >/dev/null 2>&1";
#endif

// std::system devolve o código de saída direto no Windows; nos outros sistemas ele vem codificado.
int rodar_comando(const std::string& comando) {
    std::cout.flush();  // o que já foi impresso aparece antes da saída do MARS
    const int resultado = std::system(comando.c_str());
#ifdef _WIN32
    return resultado;
#else
    return WIFEXITED(resultado) ? WEXITSTATUS(resultado) : -1;
#endif
}

std::string entre_aspas(const std::string& texto) { return "\"" + texto + "\""; }

// "nc" tira o aviso de copyright do MARS, para a saída ser só a do programa.
std::string comando_do_mars(const std::string& caminho_asm, const std::string& arquivo_entrada) {
    std::string comando = "java -jar " + entre_aspas(caminho_do_mars()) + " nc " + entre_aspas(caminho_asm);
    if (!arquivo_entrada.empty()) comando += " < " + entre_aspas(arquivo_entrada);
    return comando;
}

} // namespace

std::string caminho_do_mars() {
    return CAMINHO_DO_MARS;
}

bool mars_disponivel() {
    return std::filesystem::exists(caminho_do_mars()) && rodar_comando("java -version" + DESCARTAR_SAIDA) == 0;
}

int executar_no_mars(const std::string& caminho_asm, const std::string& arquivo_entrada,
                     const std::string& arquivo_saida) {
    std::string comando = comando_do_mars(caminho_asm, arquivo_entrada);
    if (!arquivo_saida.empty()) comando += " > " + entre_aspas(arquivo_saida);
    return rodar_comando(comando);
}

int executar_no_mars_linha_a_linha(const std::string& caminho_asm, const std::string& arquivo_entrada,
                                   const std::function<void(const std::string&)>& ao_ler_linha) {
    std::cout.flush();
    // popen lê a saída do MARS enquanto ele roda; a entrada continua sendo o teclado (ou o arquivo).
#ifdef _WIN32
    FILE* saida = _popen(comando_do_mars(caminho_asm, arquivo_entrada).c_str(), "r");
#else
    FILE* saida = popen(comando_do_mars(caminho_asm, arquivo_entrada).c_str(), "r");
#endif
    if (saida == nullptr) return -1;

    std::string linha;
    char pedaco[256];
    while (std::fgets(pedaco, sizeof pedaco, saida) != nullptr) {
        linha += pedaco;
        if (linha.back() != '\n') continue;  // a linha era maior que o pedaço: continua lendo
        linha.pop_back();
        if (!linha.empty() && linha.back() == '\r') linha.pop_back();
        ao_ler_linha(linha);
        linha.clear();
    }
    if (!linha.empty()) ao_ler_linha(linha);

#ifdef _WIN32
    return _pclose(saida);
#else
    const int resultado = pclose(saida);
    return WIFEXITED(resultado) ? WEXITSTATUS(resultado) : -1;
#endif
}
