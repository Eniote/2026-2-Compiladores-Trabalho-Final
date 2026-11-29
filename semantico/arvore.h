#ifndef SEMANTICO_ARVORE_H
#define SEMANTICO_ARVORE_H

#include <ostream>
#include <string>

// Contrato da árvore sintática do C-.
//
// O parser (sintatico.y) monta a árvore exatamente neste formato e entrega a
// raiz para o analisador semântico. A organização segue o TreeNode do
// compilador TINY (Louden, globals.h): cada nó tem até 3 filhos e um ponteiro
// para o próximo irmão. Listas (declarações, parâmetros, comandos, argumentos)
// são encadeadas pelo campo irmao, e não por filhos.
//
// Formato de cada tipo de nó (o que o parser deve preencher):
//
//   Declarações (tipo_no = Declaracao)
//     Variavel        int x;          nome, tipo_declarado
//     Vetor           int a[10];      nome, tipo_declarado, valor = tamanho (10)
//     Funcao          int f(...){}    nome, tipo_declarado (tipo de retorno),
//                                     filho[0] = lista de parâmetros (nullptr para "void"),
//                                     filho[1] = corpo (comando Composto)
//     Parametro       int x           nome, tipo_declarado
//     ParametroVetor  int a[]         nome, tipo_declarado
//
//   Comandos (tipo_no = Comando)
//     Composto        { ... }         filho[0] = lista de declarações locais (ou nullptr),
//                                     filho[1] = lista de comandos (ou nullptr)
//     Se              if (c) s1 else s2   filho[0] = c, filho[1] = s1, filho[2] = s2 (ou nullptr)
//     Enquanto        while (c) s     filho[0] = c, filho[1] = s
//     Retorno         return e;       filho[0] = e (nullptr em "return;")
//
//   Expressões (tipo_no = Expressao)
//     Atribuicao      v = e           filho[0] = v (Variavel ou VetorIndexado), filho[1] = e
//     Operacao        e1 op e2        operador, filho[0] = e1, filho[1] = e2
//     Constante       5               valor
//     Variavel        x               nome
//     VetorIndexado   a[e]            nome, filho[0] = e (o índice)
//     Chamada         f(e1, e2)       nome, filho[0] = lista de argumentos (ou nullptr)
//
//   O comando de expressão "e;" vira o próprio nó da expressão e, dentro da
//   lista de comandos. O comando vazio ";" não gera nó (nullptr).
//   O campo linha deve ser preenchido em todos os nós: as mensagens de erro usam ele.

enum class TipoNo { Declaracao, Comando, Expressao };

enum class TipoDeclaracao { Variavel, Vetor, Funcao, Parametro, ParametroVetor };

enum class TipoComando { Composto, Se, Enquanto, Retorno };

enum class TipoExpressao { Atribuicao, Operacao, Constante, Variavel, VetorIndexado, Chamada };

// Operadores binários do C- (addop, mulop e relop da gramática).
enum class Operador {
    Soma, Subtracao, Multiplicacao, Divisao,
    Menor, MenorIgual, Maior, MaiorIgual, Igual, Diferente
};

// Tipos de dado. O C- só tem int e void, mas o semântico precisa distinguir
// também o vetor (int a[10] ou o parâmetro int a[]) do int simples.
enum class TipoDado {
    Indefinido,    // ainda não foi anotado pelo semântico
    Void,
    Inteiro,
    VetorInteiro,
    Erro           // tipo interno: marca uma expressão que já teve erro reportado,
                   // para não reclamar de novo dela (evita erros em cascata)
};

// Entrada da tabela de símbolos (definida em tabela_simbolos.h).
// Aqui basta saber que ela existe, pois o nó só guarda um ponteiro.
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
    // Em expressões: o tipo calculado (int, int[], void ou erro).
    TipoDado tipo = TipoDado::Indefinido;
    // Em declarações e em usos de nomes (Variavel, VetorIndexado, Chamada):
    // a entrada da tabela de símbolos. A geração de código usa esse ponteiro
    // para saber o escopo e a posição de memória sem buscar o nome de novo.
    Simbolo* simbolo = nullptr;
};

// Criação de nós (usadas nas ações do parser). Os campos não citados
// ficam com os valores padrão acima.
NoArvore* novo_no_declaracao(TipoDeclaracao tipo, int linha);
NoArvore* novo_no_comando(TipoComando tipo, int linha);
NoArvore* novo_no_expressao(TipoExpressao tipo, int linha);

// Coloca "novo" no fim da lista de irmãos que começa em "lista" e devolve o
// início da lista. Aceita lista vazia (nullptr) e novo vazio (comando ";").
// Exemplo de uso no parser:
//   declaration_list : declaration_list declaration { $$ = adicionar_irmao($1, $2); }
NoArvore* adicionar_irmao(NoArvore* lista, NoArvore* novo);

// Libera a árvore inteira (filhos e irmãos).
void liberar_arvore(NoArvore* raiz);

// Imprime a árvore no terminal, um nó por linha, usando ├── e └──.
// Se o semântico já anotou os tipos, eles aparecem depois de "->", e o
// símbolo de cada nome aparece entre colchetes (escopo e posição de memória).
void imprimir_arvore(const NoArvore* raiz, std::ostream& saida);

// Nomes usados nas mensagens e na impressão.
std::string nome_do_tipo(TipoDado tipo);
std::string texto_do_operador(Operador operador);

#endif // SEMANTICO_ARVORE_H
