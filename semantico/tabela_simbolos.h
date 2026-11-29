#ifndef SEMANTICO_TABELA_SIMBOLOS_H
#define SEMANTICO_TABELA_SIMBOLOS_H

#include <array>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "arvore.h"

// Tabela de símbolos com escopos aninhados (Louden, seção 6.3).
//
// Estrutura escolhida: uma PILHA DE ESCOPOS, em que cada escopo tem a sua
// própria TABELA HASH.
//
//   topo  -> [ bloco do while ]  hash { i }
//            [ função main    ]  hash { x, y }
//   fundo -> [ global         ]  hash { input, output, gcd, main }
//
//   - Entrar num bloco { } empilha um escopo novo e vazio.
//   - Declarar um nome insere só no escopo do topo. Por isso a redeclaração
//     é verificada só no topo: "int x;" em f e outro "int x;" em main não
//     conflitam, porque estão em escopos diferentes.
//   - Buscar um nome olha do topo para o fundo e para no primeiro que achar.
//     Assim a declaração mais interna esconde as de fora (regra do aninhamento
//     mais próximo).
//   - Sair do bloco desempilha o escopo, e os nomes dele deixam de ser visíveis.
//
// Cada hash é um vetor de "baldes", e cada balde é uma lista encadeada dos
// símbolos cujo nome caiu naquela posição (encadeamento separado, como no
// symtab.c do TINY). O tamanho primo (211) e a função de hash também vêm de lá.
//
// Os escopos desempilhados NÃO são apagados: eles saem da pilha, mas continuam
// guardados. Isso é necessário porque os nós da árvore apontam para os
// símbolos (campo simbolo), e a geração de código ainda vai usar esses
// ponteiros. Também permite imprimir a tabela completa no fim.

constexpr int TAMANHO_HASH = 211;

enum class CategoriaSimbolo { Variavel, Funcao };

// Onde a variável fica na memória. A geração de código usa isso para escolher
// a base do endereço (área global, parâmetros ou variáveis locais da função).
enum class Armazenamento { Nenhum, Global, Parametro, Local };

constexpr int TAMANHO_INT = 4;  // bytes de um int no MIPS

struct Simbolo {
    std::string nome;
    CategoriaSimbolo categoria = CategoriaSimbolo::Variavel;
    // Variável: Inteiro ou VetorInteiro (Erro se foi declarada como void).
    // Função: o tipo de retorno.
    TipoDado tipo = TipoDado::Inteiro;

    int linha_da_declaracao = 0;     // 0 nas funções pré-definidas
    std::vector<int> linhas_de_uso;

    // Escopo (preenchidos por inserir()).
    int nivel = 0;                   // 0 = global, 1 = função, 2 ou mais = blocos internos
    std::string nome_do_escopo;

    // Memória (para a geração de código).
    Armazenamento armazenamento = Armazenamento::Nenhum;
    int deslocamento = 0;            // em bytes, contado a partir do início da sua área
    int tamanho = 0;                 // em bytes: int = 4, vetor = 4 * elementos,
                                     // parâmetro vetor = 4 (guarda só o endereço)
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

    // Desempilha o escopo do topo (ele continua guardado para impressão).
    void sair_escopo();

    // Insere o símbolo no escopo do topo e devolve o ponteiro para a cópia
    // guardada na tabela. Devolve nullptr se o nome já existe nesse escopo
    // (quem chama reporta a redeclaração).
    Simbolo* inserir(const Simbolo& simbolo);

    // Procura do escopo do topo até o global. nullptr se não achar.
    Simbolo* buscar(const std::string& nome) const;

    // Procura só no escopo do topo (para detectar redeclaração).
    Simbolo* buscar_no_escopo_atual(const std::string& nome) const;

    int nivel_atual() const;
    std::string nome_do_escopo_atual() const;

    // Imprime todos os escopos (abertos e já fechados), na ordem em que
    // foram criados, com os símbolos de cada um.
    void imprimir(std::ostream& saida) const;

private:
    std::vector<std::unique_ptr<Escopo>> todos_os_escopos;  // dono, na ordem de criação
    std::vector<Escopo*> pilha;                             // escopos visíveis agora
};

// "variável", "vetor", "parâmetro", "parâmetro vetor" ou "função", para
// mensagens e impressão.
std::string descrever_categoria(const Simbolo& simbolo);

#endif // SEMANTICO_TABELA_SIMBOLOS_H
