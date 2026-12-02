#include "erros.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <io.h>
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#else
#include <unistd.h>
#endif

namespace {

// Estado do módulo; o resto do compilador só usa as funções do erros.h.
std::vector<Erro> erros;
std::vector<std::string> linhas_do_fonte;
std::ostream* saida_de_erros = &std::cerr;
ModoDeCores modo_de_cores = ModoDeCores::Automatico;

// Sequências ANSI de cor; o terminal as interpreta em vez de mostrá-las.
const std::string COR_DA_ETAPA = "\033[1;31m";  // vermelho, negrito
const std::string NEGRITO = "\033[1m";
const std::string SEM_COR = "\033[0m";

// No Windows o console só interpreta as cores depois de ativado; nos outros sistemas já vem ativado.
bool ativar_cores_no_console() {
#ifdef _WIN32
    HANDLE console = GetStdHandle(STD_ERROR_HANDLE);
    DWORD modo = 0;
    return GetConsoleMode(console, &modo) && SetConsoleMode(console, modo | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#else
    return true;
#endif
}

bool erros_vao_para_um_terminal() {
#ifdef _WIN32
    return _isatty(_fileno(stderr));
#else
    return isatty(fileno(stderr));
#endif
}

// Decidido uma vez só: o terminal não muda durante a execução.
bool terminal_aceita_cores() {
    static const bool aceita = std::getenv("NO_COLOR") == nullptr && erros_vao_para_um_terminal() &&
                               ativar_cores_no_console();
    return aceita;
}

bool usar_cores() {
    switch (modo_de_cores) {
        case ModoDeCores::Nunca:      return false;
        case ModoDeCores::Sempre:     return true;
        case ModoDeCores::Automatico: return saida_de_erros == &std::cerr && terminal_aceita_cores();
    }
    return false;
}

// O texto com a cor, se as cores estão ligadas.
std::string colorir(const std::string& texto, const std::string& cor) {
    return usar_cores() ? cor + texto + SEM_COR : texto;
}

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

bool eh_letra_de_nome(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
}

// Posição do trecho na linha (npos se não achar). Um nome só casa como palavra inteira: "x" não casa dentro de "max".
size_t procurar_trecho(const std::string& linha, const std::string& trecho) {
    for (size_t inicio = linha.find(trecho); inicio != std::string::npos; inicio = linha.find(trecho, inicio + 1)) {
        const size_t fim = inicio + trecho.size();
        const bool separado_antes = !eh_letra_de_nome(trecho.front()) || inicio == 0 ||
                                    !eh_letra_de_nome(linha[inicio - 1]);
        const bool separado_depois = !eh_letra_de_nome(trecho.back()) || fim == linha.size() ||
                                     !eh_letra_de_nome(linha[fim]);
        if (separado_antes && separado_depois) return inicio;
    }
    return std::string::npos;
}

// Quantas colunas o texto ocupa no terminal: cada letra acentuada tem mais de um byte em UTF-8.
size_t largura_na_tela(const std::string& texto) {
    size_t largura = 0;
    for (char c : texto) {
        if ((static_cast<unsigned char>(c) & 0xC0) != 0x80) largura++;  // pula os bytes de continuação
    }
    return largura;
}

// Linha embaixo do código com ^^^^ sob o trecho do erro; "" se não der para saber onde ele está.
std::string marcador(const std::string& linha_original, const std::string& trecho, int coluna) {
    const std::string linha = trocar_tabulacoes(linha_original);
    size_t inicio = std::string::npos;
    if (coluna > 0) {
        const size_t antes = std::min(static_cast<size_t>(coluna - 1), linha_original.size());
        inicio = trocar_tabulacoes(linha_original.substr(0, antes)).size();
    } else if (!trecho.empty()) {
        inicio = procurar_trecho(linha, trecho);
    }
    if (inicio == std::string::npos) return "";

    const size_t largura = trecho.empty() ? 1 : largura_na_tela(trecho);
    return std::string(largura_na_tela(linha.substr(0, inicio)), ' ') + std::string(largura, '^');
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
        case Etapa::Execucao:      return "Execução";
    }
    return "?";
}

void reportar_erro(Etapa etapa, int linha, const std::string& mensagem, const std::string& trecho, int coluna) {
    erros.push_back({etapa, linha, mensagem});

    // Esvazia o cout antes de escrever no cerr, para a ordem das mensagens não se misturar.
    std::cout.flush();

    std::ostream& saida = *saida_de_erros;
    const std::string onde = linha > 0 ? "linha " + std::to_string(linha) + ": " : "";
    saida << colorir("[" + nome_da_etapa(etapa) + "]", COR_DA_ETAPA) << " " << colorir(onde + mensagem, NEGRITO) << "\n";

    // Mostra a linha do código onde está o erro e marca o trecho, como os compiladores de verdade.
    if (linha > 0 && linha <= static_cast<int>(linhas_do_fonte.size())) {
        const std::string& codigo = linhas_do_fonte[linha - 1];
        std::string numero = std::to_string(linha);
        numero.insert(0, numero.size() < 6 ? 6 - numero.size() : 0, ' ');
        saida << numero << " | " << trocar_tabulacoes(codigo) << "\n";

        const std::string marca = marcador(codigo, trecho, coluna);
        if (!marca.empty()) {
            const size_t espacos = marca.find('^');
            saida << std::string(numero.size(), ' ') << " | " << marca.substr(0, espacos)
                  << colorir(marca.substr(espacos), COR_DA_ETAPA) << "\n";
        }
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

void definir_cores(ModoDeCores modo) {
    modo_de_cores = modo;
    // Forçando as cores, o console do Windows ainda precisa ser ativado (fora dele, como no CLion, não faz nada).
    if (modo == ModoDeCores::Sempre) ativar_cores_no_console();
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
    const Etapa etapas[] = {Etapa::Lexica, Etapa::Sintatica, Etapa::Semantica, Etapa::GeracaoCodigo, Etapa::Execucao};
    bool primeira = true;
    for (Etapa etapa : etapas) {
        const int quantidade = quantidade_de_erros(etapa);
        if (quantidade == 0) continue;
        saida << (primeira ? "" : ", ") << nome_da_etapa(etapa) << ": " << quantidade;
        primeira = false;
    }
    saida << ").\n";
}
