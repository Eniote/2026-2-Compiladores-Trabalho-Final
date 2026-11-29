#include "arvore.h"

#include <vector>

#include "tabela_simbolos.h"

NoArvore* novo_no_declaracao(TipoDeclaracao tipo, int linha) {
    NoArvore* no = new NoArvore();
    no->tipo_no = TipoNo::Declaracao;
    no->declaracao = tipo;
    no->linha = linha;
    return no;
}

NoArvore* novo_no_comando(TipoComando tipo, int linha) {
    NoArvore* no = new NoArvore();
    no->tipo_no = TipoNo::Comando;
    no->comando = tipo;
    no->linha = linha;
    return no;
}

NoArvore* novo_no_expressao(TipoExpressao tipo, int linha) {
    NoArvore* no = new NoArvore();
    no->tipo_no = TipoNo::Expressao;
    no->expressao = tipo;
    no->linha = linha;
    return no;
}

NoArvore* adicionar_irmao(NoArvore* lista, NoArvore* novo) {
    if (lista == nullptr) return novo;
    if (novo == nullptr) return lista;

    NoArvore* ultimo = lista;
    while (ultimo->irmao != nullptr) {
        ultimo = ultimo->irmao;
    }
    ultimo->irmao = novo;
    return lista;
}

void liberar_arvore(NoArvore* raiz) {
    // Os irmãos são percorridos com um laço (e não com recursão) porque uma
    // lista de comandos pode ser longa; a recursão fica só para os filhos.
    while (raiz != nullptr) {
        for (NoArvore* filho : raiz->filho) {
            liberar_arvore(filho);
        }
        NoArvore* proximo = raiz->irmao;
        delete raiz;
        raiz = proximo;
    }
}

std::string nome_do_tipo(TipoDado tipo) {
    switch (tipo) {
        case TipoDado::Indefinido:   return "indefinido";
        case TipoDado::Void:         return "void";
        case TipoDado::Inteiro:      return "int";
        case TipoDado::VetorInteiro: return "int[]";
        case TipoDado::Erro:         return "erro";
    }
    return "?";
}

std::string texto_do_operador(Operador operador) {
    switch (operador) {
        case Operador::Soma:          return "+";
        case Operador::Subtracao:     return "-";
        case Operador::Multiplicacao: return "*";
        case Operador::Divisao:       return "/";
        case Operador::Menor:         return "<";
        case Operador::MenorIgual:    return "<=";
        case Operador::Maior:         return ">";
        case Operador::MaiorIgual:    return ">=";
        case Operador::Igual:         return "==";
        case Operador::Diferente:     return "!=";
    }
    return "?";
}

namespace {

std::string texto_da_declaracao(const NoArvore& no) {
    const std::string tipo = nome_do_tipo(no.tipo_declarado);
    switch (no.declaracao) {
        case TipoDeclaracao::Variavel:       return "Declaração de variável " + no.nome + ": " + tipo;
        case TipoDeclaracao::Vetor:          return "Declaração de vetor " + no.nome + "[" + std::to_string(no.valor) + "]: " + tipo;
        case TipoDeclaracao::Funcao:         return "Declaração de função " + no.nome + " (retorna " + tipo + ")";
        case TipoDeclaracao::Parametro:      return "Parâmetro " + no.nome + ": " + tipo;
        case TipoDeclaracao::ParametroVetor: return "Parâmetro " + no.nome + "[]: " + tipo;
    }
    return "Declaração ?";
}

std::string texto_do_comando(const NoArvore& no) {
    switch (no.comando) {
        case TipoComando::Composto: return "Bloco { }";
        case TipoComando::Se:       return "If";
        case TipoComando::Enquanto: return "While";
        case TipoComando::Retorno:  return "Return";
    }
    return "Comando ?";
}

std::string texto_da_expressao(const NoArvore& no) {
    switch (no.expressao) {
        case TipoExpressao::Atribuicao:    return "Atribuição =";
        case TipoExpressao::Operacao:      return "Operação " + texto_do_operador(no.operador);
        case TipoExpressao::Constante:     return "Constante " + std::to_string(no.valor);
        case TipoExpressao::Variavel:      return "Variável " + no.nome;
        case TipoExpressao::VetorIndexado: return "Vetor indexado " + no.nome + "[ ]";
        case TipoExpressao::Chamada:       return "Chamada " + no.nome + "( )";
    }
    return "Expressão ?";
}

// Etiqueta colocada pelo semântico: em que escopo o nome foi declarado e
// onde ele fica na memória. Mostra que cada uso já aponta para a sua
// declaração (ex.: o x de minloc é o local, e não o vetor global).
std::string texto_da_etiqueta(const Simbolo& simbolo) {
    if (simbolo.pre_definida) return "função pré-definida";

    std::string texto = "escopo " + simbolo.nome_do_escopo;
    switch (simbolo.armazenamento) {
        case Armazenamento::Global:    texto += ", global +"; break;
        case Armazenamento::Parametro: texto += ", parâmetro +"; break;
        case Armazenamento::Local:     texto += ", local +"; break;
        case Armazenamento::Nenhum:    return texto;  // funções não têm deslocamento
    }
    return texto + std::to_string(simbolo.deslocamento);
}

std::string texto_do_no(const NoArvore& no) {
    std::string texto;
    switch (no.tipo_no) {
        case TipoNo::Declaracao: texto = texto_da_declaracao(no); break;
        case TipoNo::Comando:    texto = texto_do_comando(no); break;
        case TipoNo::Expressao:  texto = texto_da_expressao(no); break;
    }
    texto += "  (linha " + std::to_string(no.linha) + ")";

    // Anotação do semântico: só aparece depois que o tipo foi calculado.
    if (no.tipo != TipoDado::Indefinido) {
        texto += "  -> " + nome_do_tipo(no.tipo);
    }
    if (no.simbolo != nullptr) {
        texto += "  [" + texto_da_etiqueta(*no.simbolo) + "]";
    }
    return texto;
}

// Os "filhos visíveis" de um nó são todos os nós das listas penduradas em
// filho[0], filho[1] e filho[2], na ordem. Assim a lista de parâmetros e o
// corpo de uma função aparecem como filhos dela, um embaixo do outro.
std::vector<const NoArvore*> filhos_visiveis(const NoArvore& no) {
    std::vector<const NoArvore*> filhos;
    for (const NoArvore* lista : no.filho) {
        for (const NoArvore* atual = lista; atual != nullptr; atual = atual->irmao) {
            filhos.push_back(atual);
        }
    }
    return filhos;
}

// Mesmo esquema de prefixos do parser_ll1: o prefixo acumula as linhas
// verticais dos níveis de cima, e o último filho fecha a linha do seu nível.
void imprimir_no(const NoArvore& no, const std::string& prefixo, bool eh_ultimo,
                 bool eh_raiz, std::ostream& saida) {
    if (eh_raiz) {
        saida << texto_do_no(no) << "\n";
    } else {
        saida << prefixo << (eh_ultimo ? "└── " : "├── ") << texto_do_no(no) << "\n";
    }

    const std::string prefixo_dos_filhos =
        eh_raiz ? "" : prefixo + (eh_ultimo ? "    " : "│   ");
    const std::vector<const NoArvore*> filhos = filhos_visiveis(no);
    for (size_t i = 0; i < filhos.size(); i++) {
        imprimir_no(*filhos[i], prefixo_dos_filhos, i + 1 == filhos.size(), false, saida);
    }
}

} // namespace

void imprimir_arvore(const NoArvore* raiz, std::ostream& saida) {
    // A raiz do programa é uma lista de declarações (irmãos), e cada uma
    // delas é impressa como uma árvore separada.
    if (raiz == nullptr) {
        saida << "(árvore vazia)\n";
        return;
    }
    for (const NoArvore* declaracao = raiz; declaracao != nullptr; declaracao = declaracao->irmao) {
        imprimir_no(*declaracao, "", true, true, saida);
    }
}
