#include "erros.h"

#include <fstream>
#include <iostream>
#include <sstream>

namespace {

// Estado do módulo; o resto do compilador só usa as funções do erros.h.
std::vector<Erro> erros;
std::vector<std::string> linhas_do_fonte;
std::ostream* saida_de_erros = &std::cerr;

std::vector<std::string> separar_linhas(std::istream& entrada) {
    std::vector<std::string> linhas;
    std::string linha;
    while (std::getline(entrada, linha)) {
        // Arquivos salvos no Windows terminam as linhas com \r\n.
        if (!linha.empty() && linha.back() == '\r') linha.pop_back();
        linhas.push_back(linha);
    }
    return linhas;
}

// Troca tabulações por espaços para o trecho ficar alinhado no terminal.
std::string trocar_tabulacoes(const std::string& linha) {
    std::string resultado;
    for (char c : linha) {
        if (c == '\t') resultado += "    ";
        else resultado += c;
    }
    return resultado;
}

// Plural simples para o resumo ("1 erro", "2 erros").
std::string contar(int quantidade, const std::string& singular, const std::string& plural) {
    return std::to_string(quantidade) + " " + (quantidade == 1 ? singular : plural);
}

} // namespace

std::string nome_da_etapa(Etapa etapa) {
    switch (etapa) {
        case Etapa::Lexica:        return "Léxico";
        case Etapa::Sintatica:     return "Sintático";
        case Etapa::Semantica:     return "Semântico";
        case Etapa::GeracaoCodigo: return "Geração de código";
    }
    return "?";
}

void reportar_erro(Etapa etapa, int linha, const std::string& mensagem) {
    erros.push_back({etapa, linha, mensagem});

    // Esvazia o cout antes de escrever no cerr, para a ordem das mensagens não se misturar.
    std::cout.flush();

    std::ostream& saida = *saida_de_erros;
    saida << "[" << nome_da_etapa(etapa) << "] ";
    if (linha > 0) saida << "linha " << linha << ": ";
    saida << mensagem << "\n";

    // Mostra a linha do código onde está o erro, como os compiladores de verdade.
    if (linha > 0 && linha <= static_cast<int>(linhas_do_fonte.size())) {
        std::string numero = std::to_string(linha);
        numero.insert(0, numero.size() < 6 ? 6 - numero.size() : 0, ' ');
        saida << numero << " | " << trocar_tabulacoes(linhas_do_fonte[linha - 1]) << "\n";
    }
}

bool carregar_codigo_fonte(const std::string& caminho) {
    std::ifstream arquivo(caminho);
    if (!arquivo) return false;
    linhas_do_fonte = separar_linhas(arquivo);
    return true;
}

void definir_codigo_fonte(const std::string& texto) {
    std::istringstream entrada(texto);
    linhas_do_fonte = separar_linhas(entrada);
}

std::string linha_do_codigo_fonte(int linha) {
    if (linha <= 0 || linha > static_cast<int>(linhas_do_fonte.size())) return "";
    const std::string& texto = linhas_do_fonte[linha - 1];
    const size_t inicio = texto.find_first_not_of(" \t");
    return inicio == std::string::npos ? "" : texto.substr(inicio);
}

void definir_saida_de_erros(std::ostream& saida) {
    saida_de_erros = &saida;
}

int quantidade_de_erros() {
    return static_cast<int>(erros.size());
}

int quantidade_de_erros(Etapa etapa) {
    int quantidade = 0;
    for (const Erro& erro : erros) {
        if (erro.etapa == etapa) quantidade++;
    }
    return quantidade;
}

const std::vector<Erro>& erros_registrados() {
    return erros;
}

void limpar_erros() {
    erros.clear();
    linhas_do_fonte.clear();
}

void imprimir_resumo_de_erros(std::ostream& saida) {
    if (erros.empty()) {
        saida << "Nenhum erro encontrado.\n";
        return;
    }

    // Exemplo: "3 erros encontrados (Léxico: 1, Semântico: 2)."
    saida << contar(quantidade_de_erros(), "erro encontrado", "erros encontrados") << " (";
    const Etapa etapas[] = {Etapa::Lexica, Etapa::Sintatica, Etapa::Semantica, Etapa::GeracaoCodigo};
    bool primeira = true;
    for (Etapa etapa : etapas) {
        const int quantidade = quantidade_de_erros(etapa);
        if (quantidade == 0) continue;
        saida << (primeira ? "" : ", ") << nome_da_etapa(etapa) << ": " << quantidade;
        primeira = false;
    }
    saida << ").\n";
}
