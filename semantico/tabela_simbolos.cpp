#include "tabela_simbolos.h"

#include <algorithm>

namespace {

// Função de hash do symtab.c do TINY (Louden): a cada caractere, desloca o
// valor acumulado 4 bits para a esquerda, soma o caractere e tira o resto
// pelo tamanho da tabela. Nomes parecidos ("x1", "x2") caem em baldes
// diferentes, e o resto mantém o índice dentro do vetor.
int calcular_hash(const std::string& nome) {
    constexpr int DESLOCAMENTO = 4;
    int valor = 0;
    for (unsigned char c : nome) {
        valor = ((valor << DESLOCAMENTO) + c) % TAMANHO_HASH;
    }
    return valor;
}

Simbolo* buscar_no_escopo(const Escopo& escopo, const std::string& nome) {
    for (Simbolo* atual = escopo.baldes[calcular_hash(nome)]; atual != nullptr;
         atual = atual->proximo_no_balde) {
        if (atual->nome == nome) return atual;
    }
    return nullptr;
}

// ---- Impressão ----

// Largura visível de um texto UTF-8 (conta caracteres, não bytes),
// para alinhar as colunas mesmo com acentos.
size_t largura_visivel(const std::string& texto) {
    size_t largura = 0;
    for (unsigned char c : texto) {
        if ((c & 0xC0) != 0x80) largura++;
    }
    return largura;
}

std::string completar_com_espacos(const std::string& texto, size_t largura) {
    const size_t atual = largura_visivel(texto);
    return texto + std::string(largura > atual ? largura - atual : 0, ' ');
}

// Tipo da função no formato "int(int, int[])".
std::string assinatura(const Simbolo& funcao) {
    std::string texto = nome_do_tipo(funcao.tipo) + "(";
    if (funcao.tipos_dos_parametros.empty()) {
        texto += "void";
    }
    for (size_t i = 0; i < funcao.tipos_dos_parametros.size(); i++) {
        if (i > 0) texto += ", ";
        texto += nome_do_tipo(funcao.tipos_dos_parametros[i]);
    }
    return texto + ")";
}

std::string descrever_memoria(const Simbolo& simbolo) {
    if (simbolo.categoria == CategoriaSimbolo::Funcao) {
        if (simbolo.pre_definida) return "-";
        return "locais: " + std::to_string(simbolo.tamanho_das_locais) + " bytes";
    }

    std::string area;
    switch (simbolo.armazenamento) {
        case Armazenamento::Global:    area = "global"; break;
        case Armazenamento::Parametro: area = "parâmetro"; break;
        case Armazenamento::Local:     area = "local"; break;
        case Armazenamento::Nenhum:    return "-";
    }
    return area + " +" + std::to_string(simbolo.deslocamento) +
           " (" + std::to_string(simbolo.tamanho) + " bytes)";
}

std::string descrever_linhas_de_uso(const Simbolo& simbolo) {
    std::string texto;
    for (int linha : simbolo.linhas_de_uso) {
        if (!texto.empty()) texto += ", ";
        texto += std::to_string(linha);
    }
    return texto.empty() ? "-" : texto;
}

void imprimir_escopo(const Escopo& escopo, std::ostream& saida) {
    saida << "Escopo " << escopo.nome << " (nível " << escopo.nivel << ")\n";
    if (escopo.simbolos.empty()) {
        saida << "  (nenhum símbolo)\n\n";
        return;
    }

    std::vector<std::vector<std::string>> linhas;
    linhas.push_back({"Nome", "Categoria", "Tipo", "Memória", "Declarado", "Usado nas linhas"});
    for (const auto& simbolo : escopo.simbolos) {
        const bool eh_funcao = simbolo->categoria == CategoriaSimbolo::Funcao;
        linhas.push_back({
            simbolo->nome,
            descrever_categoria(*simbolo),
            eh_funcao ? assinatura(*simbolo) : nome_do_tipo(simbolo->tipo),
            descrever_memoria(*simbolo),
            simbolo->pre_definida ? "pré-definida" : "linha " + std::to_string(simbolo->linha_da_declaracao),
            descrever_linhas_de_uso(*simbolo),
        });
    }

    // Largura de cada coluna = maior texto daquela coluna.
    std::vector<size_t> larguras(linhas[0].size(), 0);
    for (const auto& linha : linhas) {
        for (size_t coluna = 0; coluna < linha.size(); coluna++) {
            larguras[coluna] = std::max(larguras[coluna], largura_visivel(linha[coluna]));
        }
    }

    for (size_t i = 0; i < linhas.size(); i++) {
        saida << " ";
        for (size_t coluna = 0; coluna < linhas[i].size(); coluna++) {
            // A última coluna não precisa de espaços no fim.
            const bool eh_ultima = (coluna + 1 == linhas[i].size());
            saida << " " << (eh_ultima ? linhas[i][coluna]
                                       : completar_com_espacos(linhas[i][coluna], larguras[coluna]));
        }
        saida << "\n";
        if (i == 0) {  // traço embaixo do cabeçalho
            saida << " ";
            for (size_t largura : larguras) saida << " " << std::string(largura, '-');
            saida << "\n";
        }
    }
    saida << "\n";
}

} // namespace

std::string descrever_categoria(const Simbolo& simbolo) {
    if (simbolo.categoria == CategoriaSimbolo::Funcao) return "função";
    const bool eh_vetor = simbolo.tipo == TipoDado::VetorInteiro;
    if (simbolo.armazenamento == Armazenamento::Parametro) {
        return eh_vetor ? "parâmetro vetor" : "parâmetro";
    }
    return eh_vetor ? "vetor" : "variável";
}

void TabelaSimbolos::entrar_escopo(const std::string& nome) {
    auto escopo = std::make_unique<Escopo>();
    escopo->nome = nome;
    escopo->nivel = static_cast<int>(pilha.size());  // o global fica no nível 0
    pilha.push_back(escopo.get());
    todos_os_escopos.push_back(std::move(escopo));
}

void TabelaSimbolos::sair_escopo() {
    if (!pilha.empty()) pilha.pop_back();
}

Simbolo* TabelaSimbolos::inserir(const Simbolo& simbolo) {
    if (pilha.empty() || buscar_no_escopo_atual(simbolo.nome) != nullptr) {
        return nullptr;
    }

    Escopo& escopo = *pilha.back();
    auto novo = std::make_unique<Simbolo>(simbolo);
    novo->nivel = escopo.nivel;
    novo->nome_do_escopo = escopo.nome;

    // Insere no início da lista do balde: é mais simples e, como o nome ainda
    // não existe neste escopo, a ordem dentro do balde não importa.
    const int balde = calcular_hash(novo->nome);
    novo->proximo_no_balde = escopo.baldes[balde];
    escopo.baldes[balde] = novo.get();

    Simbolo* ponteiro = novo.get();
    escopo.simbolos.push_back(std::move(novo));
    return ponteiro;
}

Simbolo* TabelaSimbolos::buscar(const std::string& nome) const {
    // Do topo para o fundo: o escopo mais interno tem prioridade.
    for (auto escopo = pilha.rbegin(); escopo != pilha.rend(); ++escopo) {
        if (Simbolo* simbolo = buscar_no_escopo(**escopo, nome)) {
            return simbolo;
        }
    }
    return nullptr;
}

Simbolo* TabelaSimbolos::buscar_no_escopo_atual(const std::string& nome) const {
    if (pilha.empty()) return nullptr;
    return buscar_no_escopo(*pilha.back(), nome);
}

int TabelaSimbolos::nivel_atual() const {
    return static_cast<int>(pilha.size()) - 1;
}

std::string TabelaSimbolos::nome_do_escopo_atual() const {
    return pilha.empty() ? "" : pilha.back()->nome;
}

void TabelaSimbolos::imprimir(std::ostream& saida) const {
    for (const auto& escopo : todos_os_escopos) {
        imprimir_escopo(*escopo, saida);
    }
}
