#ifndef SEMANTICO_ARVORE_H
#define SEMANTICO_ARVORE_H

#include <ostream>
#include <string>

// Contrato da árvore sintática do C-: o parser monta neste formato e entrega a raiz ao semântico.
// Como o TreeNode do TINY: até 3 filhos, e as listas são encadeadas pelo campo irmao.
//
//   Declaração  Variavel        int x;        nome, tipo_declarado
//               Vetor           int a[10];    nome, tipo_declarado, valor = 10
//               Funcao          int f(...){}  nome, tipo_declarado, filho[0] = parâmetros (nullptr se void), filho[1] = corpo
//               Parametro       int x         nome, tipo_declarado
//               ParametroVetor  int a[]       nome, tipo_declarado
//   Comando     Composto        { ... }       filho[0] = declarações locais, filho[1] = comandos
//               Se              if/else       filho[0] = condição, filho[1] = então, filho[2] = senão ou nullptr
//               Enquanto        while         filho[0] = condição, filho[1] = corpo
//               Retorno         return e;     filho[0] = e ou nullptr
//   Expressão   Atribuicao      v = e         filho[0] = v, filho[1] = e
//               Operacao        e1 op e2      operador, filho[0] = e1, filho[1] = e2
//               Constante       5             valor
//               Variavel        x             nome
//               VetorIndexado   a[e]          nome, filho[0] = índice
//               Chamada         f(args)       nome, filho[0] = argumentos
//
// "e;" vira o próprio nó da expressão; ";" não gera nó. Todo nó precisa da linha.

enum class TipoNo { Declaracao, Comando, Expressao };

enum class TipoDeclaracao { Variavel, Vetor, Funcao, Parametro, ParametroVetor };

enum class TipoComando { Composto, Se, Enquanto, Retorno };

enum class TipoExpressao { Atribuicao, Operacao, Constante, Variavel, VetorIndexado, Chamada };

// Operadores binários do C- (addop, mulop e relop da gramática).
enum class Operador {
    Soma, Subtracao, Multiplicacao, Divisao,
    Menor, MenorIgual, Maior, MaiorIgual, Igual, Diferente
};

// O C- só tem int e void; VetorInteiro separa o vetor do int simples.
enum class TipoDado {
    Indefinido,    // ainda não foi anotado pelo semântico
    Void,
    Inteiro,
    VetorInteiro,
    Erro           // expressão com erro já avisado: aceita em silêncio, evita cascata
};

// Definida em tabela_simbolos.h; o nó só guarda um ponteiro.
struct Simbolo;

constexpr int MAX_FILHOS = 3;

struct NoArvore {
    // ---- Preenchido pelo parser ----
    TipoNo tipo_no = TipoNo::Expressao;

    // Só um destes três é usado, conforme tipo_no.
    TipoDeclaracao declaracao = TipoDeclaracao::Variavel;
    TipoComando comando = TipoComando::Composto;
    TipoExpressao expressao = TipoExpressao::Constante;

    int linha = 0;
    std::string nome;                             // identificador (variável, vetor, função, parâmetro)
    int valor = 0;                                // valor da constante ou tamanho do vetor declarado
    Operador operador = Operador::Soma;           // só em expressões Operacao
    TipoDado tipo_declarado = TipoDado::Inteiro;  // type_specifier das declarações (Inteiro ou Void)

    NoArvore* filho[MAX_FILHOS] = {nullptr, nullptr, nullptr};
    NoArvore* irmao = nullptr;

    // ---- Preenchido pelo analisador semântico ----
    // Em expressões: o tipo calculado.
    TipoDado tipo = TipoDado::Indefinido;
    // Em declarações e usos de nomes: o símbolo (escopo e memória), usado pela geração de código.
    Simbolo* simbolo = nullptr;
};

// Criação de nós nas ações do parser; os outros campos ficam com o valor padrão.
NoArvore* novo_no_declaracao(TipoDeclaracao tipo, int linha);
NoArvore* novo_no_comando(TipoComando tipo, int linha);
NoArvore* novo_no_expressao(TipoExpressao tipo, int linha);

// Põe novo no fim da lista e devolve o início; aceita nullptr nos dois (ex.: o comando ";").
NoArvore* adicionar_irmao(NoArvore* lista, NoArvore* novo);

// Libera a árvore inteira (filhos e irmãos).
void liberar_arvore(NoArvore* raiz);

// Um nó por linha; depois do semântico mostra o tipo (->) e o símbolo [escopo, memória].
void imprimir_arvore(const NoArvore* raiz, std::ostream& saida);

// Nomes usados nas mensagens e na impressão.
std::string nome_do_tipo(TipoDado tipo);
std::string texto_do_operador(Operador operador);

#endif // SEMANTICO_ARVORE_H
