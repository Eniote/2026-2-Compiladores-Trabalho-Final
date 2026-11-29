#include "exemplos.h"

#include "montar_arvore.h"

namespace {

constexpr TipoDado TIPO_INT = TipoDado::Inteiro;
constexpr TipoDado TIPO_VOID = TipoDado::Void;
using enum Operador;

// ---------------------------------------------------------------------------
// gcd: o primeiro programa de exemplo do apêndice A do Louden. Sem erros.
// ---------------------------------------------------------------------------
const char* FONTE_GCD = R"cm(/* Um programa para calcular o mdc
   pelo algoritmo de Euclides */

int gcd(int u, int v)
{
    if (v == 0) return u;
    else return gcd(v, u - u / v * v);
    /* u-u/v*v == u mod v */
}

void main(void)
{
    int x; int y;
    x = input(); y = input();
    output(gcd(x, y));
}
)cm";

NoArvore* montar_gcd() {
    // u - u / v * v  =  u - ((u / v) * v), pela precedência da gramática
    NoArvore* resto = operacao(Subtracao, variavel("u", 7),
                               operacao(Multiplicacao,
                                        operacao(Divisao, variavel("u", 7), variavel("v", 7), 7),
                                        variavel("v", 7), 7),
                               7);

    NoArvore* gcd = declaracao_funcao(TIPO_INT, "gcd",
        lista({parametro(TIPO_INT, "u", 4), parametro(TIPO_INT, "v", 4)}),
        bloco(nullptr, lista({
            se(operacao(Igual, variavel("v", 6), constante(0, 6), 6),
               retorno(variavel("u", 6), 6),
               retorno(chamada("gcd", lista({variavel("v", 7), resto}), 7), 7),
               6),
        }), 5),
        4);

    NoArvore* main = declaracao_funcao(TIPO_VOID, "main", nullptr,
        bloco(lista({declaracao_variavel(TIPO_INT, "x", 13), declaracao_variavel(TIPO_INT, "y", 13)}),
              lista({
                  atribuicao(variavel("x", 14), chamada("input", nullptr, 14), 14),
                  atribuicao(variavel("y", 14), chamada("input", nullptr, 14), 14),
                  chamada("output", lista({chamada("gcd", lista({variavel("x", 15), variavel("y", 15)}), 15)}), 15),
              }), 12),
        11);

    return lista({gcd, main});
}

// ---------------------------------------------------------------------------
// gcd_sem_declaracoes: o common_files/input.txt. Lá a linha 6 tem
// "return(v, u-u/v*v);", que é erro sintático; aqui ela foi trocada por
// "return gcd(v, u-u/v*v);", como no livro, para a árvore existir. Sobram os
// erros semânticos: x e y são usados no main sem serem declarados.
// ---------------------------------------------------------------------------
const char* FONTE_GCD_SEM_DECLARACOES = R"cm(/* A program to perform Euclid's
   Algorithm to compute gcd*/

int gcd (int u, int v){
	if(v == 0) return u;
	else return gcd(v, u-u/v*v);
	/* u-u/v*v == u mod v */
}

void main(void){
	x = input(); y = input();
	output(gcd(x, y));
}
)cm";

NoArvore* montar_gcd_sem_declaracoes() {
    NoArvore* resto = operacao(Subtracao, variavel("u", 6),
                               operacao(Multiplicacao,
                                        operacao(Divisao, variavel("u", 6), variavel("v", 6), 6),
                                        variavel("v", 6), 6),
                               6);

    NoArvore* gcd = declaracao_funcao(TIPO_INT, "gcd",
        lista({parametro(TIPO_INT, "u", 4), parametro(TIPO_INT, "v", 4)}),
        bloco(nullptr, lista({
            se(operacao(Igual, variavel("v", 5), constante(0, 5), 5),
               retorno(variavel("u", 5), 5),
               retorno(chamada("gcd", lista({variavel("v", 6), resto}), 6), 6),
               5),
        }), 4),
        4);

    NoArvore* main = declaracao_funcao(TIPO_VOID, "main", nullptr,
        bloco(nullptr, lista({
            atribuicao(variavel("x", 11), chamada("input", nullptr, 11), 11),
            atribuicao(variavel("y", 11), chamada("input", nullptr, 11), 11),
            chamada("output", lista({chamada("gcd", lista({variavel("x", 12), variavel("y", 12)}), 12)}), 12),
        }), 10),
        10);

    return lista({gcd, main});
}

// ---------------------------------------------------------------------------
// ordenacao: o segundo programa de exemplo do apêndice A (ordenação por
// seleção). Sem erros. Usa vetor global, vetor como parâmetro, while,
// bloco interno com declaração (int t) e uma variável local (x em minloc)
// que esconde o vetor global de mesmo nome.
// ---------------------------------------------------------------------------
const char* FONTE_ORDENACAO = R"cm(/* Ordenação por seleção de um vetor de 10 elementos
   (segundo programa de exemplo do apêndice A do Louden) */
int x[10];

int minloc(int a[], int low, int high)
{   int i; int x; int k;
    k = low;
    x = a[low];
    i = low + 1;
    while (i < high)
    {   if (a[i] < x)
        {   x = a[i];
            k = i; }
        i = i + 1;
    }
    return k;
}

void sort(int a[], int low, int high)
{   int i; int k;
    i = low;
    while (i < high - 1)
    {   int t;
        k = minloc(a, i, high);
        t = a[k];
        a[k] = a[i];
        a[i] = t;
        i = i + 1;
    }
}

void main(void)
{   int i;
    i = 0;
    while (i < 10)
    {   x[i] = input();
        i = i + 1; }
    sort(x, 0, 10);
    i = 0;
    while (i < 10)
    {   output(x[i]);
        i = i + 1; }
}
)cm";

// "i = i + 1;" aparece várias vezes no programa.
NoArvore* incrementar(const std::string& nome, int linha) {
    return atribuicao(variavel(nome, linha),
                      operacao(Soma, variavel(nome, linha), constante(1, linha), linha), linha);
}

NoArvore* montar_ordenacao() {
    NoArvore* vetor_global = declaracao_vetor(TIPO_INT, "x", 10, 3);

    NoArvore* minloc = declaracao_funcao(TIPO_INT, "minloc",
        lista({parametro_vetor(TIPO_INT, "a", 5), parametro(TIPO_INT, "low", 5), parametro(TIPO_INT, "high", 5)}),
        bloco(lista({declaracao_variavel(TIPO_INT, "i", 6), declaracao_variavel(TIPO_INT, "x", 6),
                     declaracao_variavel(TIPO_INT, "k", 6)}),
              lista({
                  atribuicao(variavel("k", 7), variavel("low", 7), 7),
                  atribuicao(variavel("x", 8), indexado("a", variavel("low", 8), 8), 8),
                  atribuicao(variavel("i", 9), operacao(Soma, variavel("low", 9), constante(1, 9), 9), 9),
                  enquanto(operacao(Menor, variavel("i", 10), variavel("high", 10), 10),
                      bloco(nullptr, lista({
                          se(operacao(Menor, indexado("a", variavel("i", 11), 11), variavel("x", 11), 11),
                             bloco(nullptr, lista({
                                 atribuicao(variavel("x", 12), indexado("a", variavel("i", 12), 12), 12),
                                 atribuicao(variavel("k", 13), variavel("i", 13), 13),
                             }), 12),
                             nullptr, 11),
                          incrementar("i", 14),
                      }), 11),
                      10),
                  retorno(variavel("k", 16), 16),
              }), 6),
        5);

    NoArvore* sort = declaracao_funcao(TIPO_VOID, "sort",
        lista({parametro_vetor(TIPO_INT, "a", 19), parametro(TIPO_INT, "low", 19), parametro(TIPO_INT, "high", 19)}),
        bloco(lista({declaracao_variavel(TIPO_INT, "i", 20), declaracao_variavel(TIPO_INT, "k", 20)}),
              lista({
                  atribuicao(variavel("i", 21), variavel("low", 21), 21),
                  enquanto(operacao(Menor, variavel("i", 22),
                                    operacao(Subtracao, variavel("high", 22), constante(1, 22), 22), 22),
                      bloco(lista({declaracao_variavel(TIPO_INT, "t", 23)}), lista({
                          atribuicao(variavel("k", 24),
                                     chamada("minloc", lista({variavel("a", 24), variavel("i", 24),
                                                              variavel("high", 24)}), 24), 24),
                          atribuicao(variavel("t", 25), indexado("a", variavel("k", 25), 25), 25),
                          atribuicao(indexado("a", variavel("k", 26), 26), indexado("a", variavel("i", 26), 26), 26),
                          atribuicao(indexado("a", variavel("i", 27), 27), variavel("t", 27), 27),
                          incrementar("i", 28),
                      }), 23),
                      22),
              }), 20),
        19);

    NoArvore* main = declaracao_funcao(TIPO_VOID, "main", nullptr,
        bloco(lista({declaracao_variavel(TIPO_INT, "i", 33)}),
              lista({
                  atribuicao(variavel("i", 34), constante(0, 34), 34),
                  enquanto(operacao(Menor, variavel("i", 35), constante(10, 35), 35),
                      bloco(nullptr, lista({
                          atribuicao(indexado("x", variavel("i", 36), 36), chamada("input", nullptr, 36), 36),
                          incrementar("i", 37),
                      }), 36),
                      35),
                  chamada("sort", lista({variavel("x", 38), constante(0, 38), constante(10, 38)}), 38),
                  atribuicao(variavel("i", 39), constante(0, 39), 39),
                  enquanto(operacao(Menor, variavel("i", 40), constante(10, 40), 40),
                      bloco(nullptr, lista({
                          chamada("output", lista({indexado("x", variavel("i", 41), 41)}), 41),
                          incrementar("i", 42),
                      }), 41),
                      40),
              }), 33),
        32);

    return lista({vetor_global, minloc, sort, main});
}

// ---------------------------------------------------------------------------
// com_erros: um programa com um erro semântico de cada tipo, para mostrar as
// mensagens. São 12 erros; o uso de y na linha 28 não é avisado de novo.
// ---------------------------------------------------------------------------
const char* FONTE_COM_ERROS = R"cm(/* Programa com erros semânticos de vários tipos */
int total;
int total;
void nada;

int soma(int a[], int n)
{   int i; int s;
    i = 0; s = 0;
    while (i < n)
    {   s = s + a[i];
        i = i + 1; }
    return;
}

void mostra(int x)
{   output(x);
    return x;
}

void main(void)
{   int v[3]; int k;
    k = soma(v);
    k = soma(k, 3);
    v = k + 1;
    k = mostra(k) + 1;
    if (v) k = 1;
    k = y + 2;
    k = y * 3;
    k(2);
    k[0] = 1;
}
)cm";

NoArvore* montar_com_erros() {
    NoArvore* globais = lista({
        declaracao_variavel(TIPO_INT, "total", 2),
        declaracao_variavel(TIPO_INT, "total", 3),
        declaracao_variavel(TIPO_VOID, "nada", 4),
    });

    NoArvore* soma = declaracao_funcao(TIPO_INT, "soma",
        lista({parametro_vetor(TIPO_INT, "a", 6), parametro(TIPO_INT, "n", 6)}),
        bloco(lista({declaracao_variavel(TIPO_INT, "i", 7), declaracao_variavel(TIPO_INT, "s", 7)}),
              lista({
                  atribuicao(variavel("i", 8), constante(0, 8), 8),
                  atribuicao(variavel("s", 8), constante(0, 8), 8),
                  enquanto(operacao(Menor, variavel("i", 9), variavel("n", 9), 9),
                      bloco(nullptr, lista({
                          atribuicao(variavel("s", 10),
                                     operacao(Soma, variavel("s", 10), indexado("a", variavel("i", 10), 10), 10), 10),
                          incrementar("i", 11),
                      }), 10),
                      9),
                  retorno(nullptr, 12),
              }), 7),
        6);

    NoArvore* mostra = declaracao_funcao(TIPO_VOID, "mostra",
        lista({parametro(TIPO_INT, "x", 15)}),
        bloco(nullptr, lista({
            chamada("output", lista({variavel("x", 16)}), 16),
            retorno(variavel("x", 17), 17),
        }), 16),
        15);

    NoArvore* main = declaracao_funcao(TIPO_VOID, "main", nullptr,
        bloco(lista({declaracao_vetor(TIPO_INT, "v", 3, 21), declaracao_variavel(TIPO_INT, "k", 21)}),
              lista({
                  atribuicao(variavel("k", 22), chamada("soma", lista({variavel("v", 22)}), 22), 22),
                  atribuicao(variavel("k", 23),
                             chamada("soma", lista({variavel("k", 23), constante(3, 23)}), 23), 23),
                  atribuicao(variavel("v", 24), operacao(Soma, variavel("k", 24), constante(1, 24), 24), 24),
                  atribuicao(variavel("k", 25),
                             operacao(Soma, chamada("mostra", lista({variavel("k", 25)}), 25),
                                      constante(1, 25), 25), 25),
                  se(variavel("v", 26), atribuicao(variavel("k", 26), constante(1, 26), 26), nullptr, 26),
                  atribuicao(variavel("k", 27), operacao(Soma, variavel("y", 27), constante(2, 27), 27), 27),
                  atribuicao(variavel("k", 28), operacao(Multiplicacao, variavel("y", 28), constante(3, 28), 28), 28),
                  chamada("k", lista({constante(2, 29)}), 29),
                  atribuicao(indexado("k", constante(0, 30), 30), constante(1, 30), 30),
              }), 21),
        20);

    return lista({globais, soma, mostra, main});
}

} // namespace

const std::vector<ProgramaDeExemplo>& programas_de_exemplo() {
    static const std::vector<ProgramaDeExemplo> exemplos = {
        {"gcd", "máximo divisor comum (apêndice A do Louden), sem erros", FONTE_GCD, montar_gcd},
        {"gcd_sem_declaracoes", "o common_files/input.txt: x e y não foram declarados",
         FONTE_GCD_SEM_DECLARACOES, montar_gcd_sem_declaracoes},
        {"ordenacao", "ordenação por seleção (apêndice A do Louden), sem erros", FONTE_ORDENACAO, montar_ordenacao},
        {"com_erros", "um erro semântico de cada tipo", FONTE_COM_ERROS, montar_com_erros},
    };
    return exemplos;
}

const ProgramaDeExemplo* buscar_exemplo(const std::string& nome) {
    for (const ProgramaDeExemplo& exemplo : programas_de_exemplo()) {
        if (exemplo.nome == nome) return &exemplo;
    }
    return nullptr;
}
