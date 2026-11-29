#ifndef SEMANTICO_TABELA_SIMBOLOS_H
#define SEMANTICO_TABELA_SIMBOLOS_H

#include <array>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "arvore.h"

// Tabela de símbolos (Louden 6.3): pilha de escopos, cada um com a sua hash.
// Declarar insere no topo; buscar vai do topo ao global, então o nome mais interno esconde os de fora.
// Hash de 211 baldes com encadeamento separado, como no symtab.c do TINY.
// Escopos fechados saem da pilha mas não são apagados, pois a árvore anotada aponta para os símbolos.

constexpr int TAMANHO_HASH = 211;

enum class CategoriaSimbolo { Variavel, Funcao };

// Base do endereço na geração de código: área global, de parâmetros ou de locais.
enum class Armazenamento { Nenhum, Global, Parametro, Local };

constexpr int TAMANHO_INT = 4;  // bytes de um int no MIPS

struct Simbolo {
    std::string nome;
    CategoriaSimbolo categoria = CategoriaSimbolo::Variavel;
    // Variável: Inteiro, VetorInteiro ou Erro (declarada void). Função: o tipo de retorno.
    TipoDado tipo = TipoDado::Inteiro;

    int linha_da_declaracao = 0;     // 0 nas funções pré-definidas
    std::vector<int> linhas_de_uso;

    // Escopo (preenchidos por inserir()).
    int nivel = 0;                   // 0 = global, 1 = função, 2 ou mais = blocos internos
    std::string nome_do_escopo;

    // Memória (para a geração de código).
    Armazenamento armazenamento = Armazenamento::Nenhum;
    int deslocamento = 0;            // em bytes, contado a partir do início da sua área
    int tamanho = 0;                 // bytes: int = 4, vetor = 4 * elementos, parâmetro vetor = 4
    int elementos = 0;               // elementos do vetor declarado (0 se não for vetor)

    // Só para funções.
    std::vector<TipoDado> tipos_dos_parametros;
    int tamanho_das_locais = 0;      // bytes das variáveis locais (para montar o quadro)
    bool pre_definida = false;       // input() e output()

    NoArvore* declaracao = nullptr;  // nó da declaração (nullptr nas pré-definidas)
    Simbolo* proximo_no_balde = nullptr;  // lista encadeada do balde da hash
};

struct Escopo {
    std::string nome;
    int nivel = 0;
    std::array<Simbolo*, TAMANHO_HASH> baldes{};          // início da lista de cada balde
    std::vector<std::unique_ptr<Simbolo>> simbolos;        // dono dos símbolos, na ordem de declaração
};

class TabelaSimbolos {
public:
    // Empilha um escopo novo. O escopo global é o primeiro a ser aberto.
    void entrar_escopo(const std::string& nome);

    // Desempilha o topo (o escopo continua guardado).
    void sair_escopo();

    // Insere no topo e devolve a cópia guardada; nullptr se o nome já existe nesse escopo.
    Simbolo* inserir(const Simbolo& simbolo);

    // Procura do escopo do topo até o global. nullptr se não achar.
    Simbolo* buscar(const std::string& nome) const;

    // Procura só no escopo do topo (para detectar redeclaração).
    Simbolo* buscar_no_escopo_atual(const std::string& nome) const;

    int nivel_atual() const;
    std::string nome_do_escopo_atual() const;

    // Imprime todos os escopos, abertos e fechados, na ordem de criação.
    void imprimir(std::ostream& saida) const;

private:
    std::vector<std::unique_ptr<Escopo>> todos_os_escopos;  // dono, na ordem de criação
    std::vector<Escopo*> pilha;                             // escopos visíveis agora
};

// "variável", "vetor", "parâmetro", "parâmetro vetor" ou "função".
std::string descrever_categoria(const Simbolo& simbolo);

#endif // SEMANTICO_TABELA_SIMBOLOS_H
