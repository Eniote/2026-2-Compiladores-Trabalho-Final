#include "montar_arvore.h"

NoArvore* lista(std::initializer_list<NoArvore*> nos) {
    NoArvore* inicio = nullptr;
    for (NoArvore* no : nos) {
        inicio = adicionar_irmao(inicio, no);
    }
    return inicio;
}

// ---- Declarações ----

NoArvore* declaracao_variavel(TipoDado tipo, const std::string& nome, int linha) {
    NoArvore* no = novo_no_declaracao(TipoDeclaracao::Variavel, linha);
    no->tipo_declarado = tipo;
    no->nome = nome;
    return no;
}

NoArvore* declaracao_vetor(TipoDado tipo, const std::string& nome, int tamanho, int linha) {
    NoArvore* no = novo_no_declaracao(TipoDeclaracao::Vetor, linha);
    no->tipo_declarado = tipo;
    no->nome = nome;
    no->valor = tamanho;
    return no;
}

NoArvore* declaracao_funcao(TipoDado retorno, const std::string& nome, NoArvore* parametros,
                            NoArvore* corpo, int linha) {
    NoArvore* no = novo_no_declaracao(TipoDeclaracao::Funcao, linha);
    no->tipo_declarado = retorno;
    no->nome = nome;
    no->filho[0] = parametros;
    no->filho[1] = corpo;
    return no;
}

NoArvore* parametro(TipoDado tipo, const std::string& nome, int linha) {
    NoArvore* no = novo_no_declaracao(TipoDeclaracao::Parametro, linha);
    no->tipo_declarado = tipo;
    no->nome = nome;
    return no;
}

NoArvore* parametro_vetor(TipoDado tipo, const std::string& nome, int linha) {
    NoArvore* no = novo_no_declaracao(TipoDeclaracao::ParametroVetor, linha);
    no->tipo_declarado = tipo;
    no->nome = nome;
    return no;
}

// ---- Comandos ----

NoArvore* bloco(NoArvore* declaracoes, NoArvore* comandos, int linha) {
    NoArvore* no = novo_no_comando(TipoComando::Composto, linha);
    no->filho[0] = declaracoes;
    no->filho[1] = comandos;
    return no;
}

NoArvore* se(NoArvore* condicao, NoArvore* entao, NoArvore* senao, int linha) {
    NoArvore* no = novo_no_comando(TipoComando::Se, linha);
    no->filho[0] = condicao;
    no->filho[1] = entao;
    no->filho[2] = senao;
    return no;
}

NoArvore* enquanto(NoArvore* condicao, NoArvore* corpo, int linha) {
    NoArvore* no = novo_no_comando(TipoComando::Enquanto, linha);
    no->filho[0] = condicao;
    no->filho[1] = corpo;
    return no;
}

NoArvore* retorno(NoArvore* valor, int linha) {
    NoArvore* no = novo_no_comando(TipoComando::Retorno, linha);
    no->filho[0] = valor;
    return no;
}

// ---- Expressões ----

NoArvore* atribuicao(NoArvore* destino, NoArvore* valor, int linha) {
    NoArvore* no = novo_no_expressao(TipoExpressao::Atribuicao, linha);
    no->filho[0] = destino;
    no->filho[1] = valor;
    return no;
}

NoArvore* operacao(Operador operador, NoArvore* esquerdo, NoArvore* direito, int linha) {
    NoArvore* no = novo_no_expressao(TipoExpressao::Operacao, linha);
    no->operador = operador;
    no->filho[0] = esquerdo;
    no->filho[1] = direito;
    return no;
}

NoArvore* constante(int valor, int linha) {
    NoArvore* no = novo_no_expressao(TipoExpressao::Constante, linha);
    no->valor = valor;
    return no;
}

NoArvore* variavel(const std::string& nome, int linha) {
    NoArvore* no = novo_no_expressao(TipoExpressao::Variavel, linha);
    no->nome = nome;
    return no;
}

NoArvore* indexado(const std::string& nome, NoArvore* indice, int linha) {
    NoArvore* no = novo_no_expressao(TipoExpressao::VetorIndexado, linha);
    no->nome = nome;
    no->filho[0] = indice;
    return no;
}

NoArvore* chamada(const std::string& nome, NoArvore* argumentos, int linha) {
    NoArvore* no = novo_no_expressao(TipoExpressao::Chamada, linha);
    no->nome = nome;
    no->filho[0] = argumentos;
    return no;
}
