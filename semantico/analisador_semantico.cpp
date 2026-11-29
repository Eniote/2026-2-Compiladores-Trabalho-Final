#include "analisador_semantico.h"

#include <format>
#include <set>
#include <string>

#include "erros.h"

namespace {

void erro_semantico(int linha, const std::string& mensagem) {
    reportar_erro(Etapa::Semantica, linha, mensagem);
}

// Texto usado quando um nome é redeclarado, para dizer onde está o primeiro.
std::string onde_foi_declarado(const Simbolo& simbolo) {
    if (simbolo.pre_definida) return "como função pré-definida";
    return std::format("como {}, na linha {}", descrever_categoria(simbolo), simbolo.linha_da_declaracao);
}

// Guarda o estado da passada pela árvore. Um objeto desta classe analisa um
// programa inteiro.
class AnalisadorSemantico {
public:
    explicit AnalisadorSemantico(TabelaSimbolos& tabela) : tabela(tabela) {}

    void analisar_programa(NoArvore* raiz) {
        tabela.entrar_escopo("global");
        inserir_funcoes_pre_definidas();

        for (NoArvore* declaracao = raiz; declaracao != nullptr; declaracao = declaracao->irmao) {
            if (declaracao->declaracao == TipoDeclaracao::Funcao) {
                declarar_funcao(declaracao);
            } else {
                declarar_variavel(declaracao, Armazenamento::Global);
            }
        }

        tabela.sair_escopo();
    }

private:
    TabelaSimbolos& tabela;

    // Próxima posição livre na área de variáveis globais e na área de
    // variáveis locais da função atual (em bytes).
    int deslocamento_global = 0;
    int deslocamento_local = 0;

    // Função cujo corpo está sendo analisado (nullptr se ela foi redeclarada
    // e não entrou na tabela).
    Simbolo* funcao_atual = nullptr;

    // Nomes não declarados que já foram avisados na função atual. Se "y" não
    // foi declarado e aparece em 5 linhas, o erro sai só na primeira; as
    // outras 4 seriam a mesma informação repetida.
    std::set<std::string> nao_declarados_avisados;

    // ---- Declarações ----

    // O C- não tem printf nem scanf: ler e escrever é feito com estas duas
    // funções, que já existem antes do programa começar (apêndice A):
    //   int input(void)      lê um inteiro
    //   void output(int x)   escreve um inteiro
    void inserir_funcoes_pre_definidas() {
        Simbolo input;
        input.nome = "input";
        input.categoria = CategoriaSimbolo::Funcao;
        input.tipo = TipoDado::Inteiro;
        input.pre_definida = true;
        tabela.inserir(input);

        Simbolo output;
        output.nome = "output";
        output.categoria = CategoriaSimbolo::Funcao;
        output.tipo = TipoDado::Void;
        output.tipos_dos_parametros = {TipoDado::Inteiro};
        output.pre_definida = true;
        tabela.inserir(output);
    }

    // Declaração de variável ou vetor, global ou local.
    void declarar_variavel(NoArvore* no, Armazenamento armazenamento) {
        const bool eh_vetor = no->declaracao == TipoDeclaracao::Vetor;

        Simbolo simbolo;
        simbolo.nome = no->nome;
        simbolo.categoria = CategoriaSimbolo::Variavel;
        simbolo.linha_da_declaracao = no->linha;
        simbolo.declaracao = no;
        simbolo.armazenamento = armazenamento;

        if (no->tipo_declarado == TipoDado::Void) {
            // Mesmo com erro, o nome entra na tabela (com o tipo Erro): assim
            // os usos dele mais adiante não geram "não foi declarada".
            erro_semantico(no->linha, std::format(
                "a variável '{}' não pode ser do tipo void; variáveis e vetores do C- são sempre int",
                no->nome));
            simbolo.tipo = TipoDado::Erro;
        } else if (eh_vetor && no->valor <= 0) {
            erro_semantico(no->linha, std::format(
                "o vetor '{}' deve ter tamanho maior que zero (foi declarado com {})", no->nome, no->valor));
            simbolo.tipo = TipoDado::Erro;
        } else {
            simbolo.tipo = eh_vetor ? TipoDado::VetorInteiro : TipoDado::Inteiro;
            simbolo.elementos = eh_vetor ? no->valor : 0;
            simbolo.tamanho = eh_vetor ? no->valor * TAMANHO_INT : TAMANHO_INT;
        }

        if (!inserir_ou_avisar(no, simbolo)) return;

        // Só depois de inserir com sucesso a variável ocupa memória.
        int& deslocamento = (armazenamento == Armazenamento::Global) ? deslocamento_global : deslocamento_local;
        no->simbolo->deslocamento = deslocamento;
        deslocamento += no->simbolo->tamanho;
    }

    // Parâmetro número "posicao" (0, 1, 2, ...) da função atual.
    void declarar_parametro(NoArvore* no, int posicao) {
        Simbolo simbolo;
        simbolo.nome = no->nome;
        simbolo.categoria = CategoriaSimbolo::Variavel;
        simbolo.linha_da_declaracao = no->linha;
        simbolo.declaracao = no;
        simbolo.armazenamento = Armazenamento::Parametro;
        // Cada parâmetro ocupa uma palavra: o valor (int) ou o endereço do
        // vetor (int a[]), pois o vetor é passado por referência.
        simbolo.deslocamento = posicao * TAMANHO_INT;
        simbolo.tamanho = TAMANHO_INT;

        if (no->tipo_declarado == TipoDado::Void) {
            erro_semantico(no->linha, std::format(
                "o parâmetro '{}' não pode ser do tipo void (para uma função sem parâmetros, escreva só (void))",
                no->nome));
            simbolo.tipo = TipoDado::Erro;
        } else {
            simbolo.tipo = (no->declaracao == TipoDeclaracao::ParametroVetor) ? TipoDado::VetorInteiro
                                                                               : TipoDado::Inteiro;
        }

        inserir_ou_avisar(no, simbolo);
    }

    void declarar_funcao(NoArvore* no) {
        NoArvore* parametros = no->filho[0];
        NoArvore* corpo = no->filho[1];

        Simbolo simbolo;
        simbolo.nome = no->nome;
        simbolo.categoria = CategoriaSimbolo::Funcao;
        simbolo.tipo = no->tipo_declarado;
        simbolo.linha_da_declaracao = no->linha;
        simbolo.declaracao = no;
        for (NoArvore* parametro = parametros; parametro != nullptr; parametro = parametro->irmao) {
            simbolo.tipos_dos_parametros.push_back(
                parametro->declaracao == TipoDeclaracao::ParametroVetor ? TipoDado::VetorInteiro
                                                                         : TipoDado::Inteiro);
        }

        // A função entra na tabela ANTES do corpo ser analisado. Assim ela já
        // é visível dentro dela mesma, e a recursão (gcd chamando gcd) funciona.
        inserir_ou_avisar(no, simbolo);
        funcao_atual = no->simbolo;

        // Os parâmetros e as declarações do corpo ficam no MESMO escopo, o da
        // função. Por isso o corpo não abre outro escopo, e "int f(int x) { int x; }"
        // é redeclaração.
        tabela.entrar_escopo(no->nome);
        deslocamento_local = 0;
        nao_declarados_avisados.clear();

        int posicao = 0;
        for (NoArvore* parametro = parametros; parametro != nullptr; parametro = parametro->irmao) {
            declarar_parametro(parametro, posicao++);
        }
        if (corpo != nullptr) {
            analisar_composto(corpo, false);
        }

        // Os blocos internos não reaproveitam posições: cada variável local
        // da função tem a sua. O total é o tamanho da área de locais do quadro.
        if (funcao_atual != nullptr) {
            funcao_atual->tamanho_das_locais = deslocamento_local;
        }
        tabela.sair_escopo();
        funcao_atual = nullptr;
    }

    // Insere o símbolo no escopo atual e anota o nó da declaração.
    // Se o nome já existe neste escopo, avisa a redeclaração e devolve false.
    bool inserir_ou_avisar(NoArvore* no, const Simbolo& simbolo) {
        if (Simbolo* anterior = tabela.buscar_no_escopo_atual(simbolo.nome)) {
            erro_semantico(no->linha, std::format(
                "o nome '{}' já foi declarado neste escopo ({})", simbolo.nome, onde_foi_declarado(*anterior)));
            return false;
        }
        no->simbolo = tabela.inserir(simbolo);
        return true;
    }

    // ---- Comandos ----

    // Bloco { declarações comandos }. O corpo da função já está dentro do
    // escopo da função (abrir_escopo = false); os blocos internos abrem o seu.
    void analisar_composto(NoArvore* no, bool abrir_escopo) {
        if (abrir_escopo) {
            tabela.entrar_escopo(std::format("{} > bloco da linha {}", tabela.nome_do_escopo_atual(), no->linha));
        }

        for (NoArvore* declaracao = no->filho[0]; declaracao != nullptr; declaracao = declaracao->irmao) {
            declarar_variavel(declaracao, Armazenamento::Local);
        }
        for (NoArvore* comando = no->filho[1]; comando != nullptr; comando = comando->irmao) {
            analisar_comando(comando);
        }

        if (abrir_escopo) {
            tabela.sair_escopo();
        }
    }

    void analisar_comando(NoArvore* no) {
        // O comando "e;" é o próprio nó da expressão.
        if (no->tipo_no == TipoNo::Expressao) {
            analisar_expressao(no);
            return;
        }

        switch (no->comando) {
            case TipoComando::Composto:
                analisar_composto(no, true);
                break;
            case TipoComando::Se:
                verificar_condicao(no->filho[0], "if");
                analisar_comando(no->filho[1]);
                if (no->filho[2] != nullptr) analisar_comando(no->filho[2]);
                break;
            case TipoComando::Enquanto:
                verificar_condicao(no->filho[0], "while");
                analisar_comando(no->filho[1]);
                break;
            case TipoComando::Retorno:
                if (no->filho[0] != nullptr) analisar_expressao(no->filho[0]);
                break;
        }
    }

    // A condição do if e do while precisa ser int: o C- não tem tipo booleano,
    // e o teste é "diferente de zero".
    void verificar_condicao(NoArvore* condicao, const std::string& comando) {
        const TipoDado tipo = analisar_expressao(condicao);
        exigir_inteiro(tipo, condicao, std::format("a condição do {}", comando));
    }

    // ---- Expressões ----

    // Calcula o tipo da expressão, anota em no->tipo e devolve esse tipo.
    // Os filhos são analisados antes do pai: o tipo "sobe" das folhas
    // (constantes e variáveis) até a raiz da expressão.
    TipoDado analisar_expressao(NoArvore* no) {
        TipoDado tipo = TipoDado::Erro;
        switch (no->expressao) {
            case TipoExpressao::Constante:     tipo = TipoDado::Inteiro; break;
            case TipoExpressao::Variavel:      tipo = tipo_da_variavel(no); break;
            case TipoExpressao::VetorIndexado: tipo = tipo_do_vetor_indexado(no); break;
            case TipoExpressao::Chamada:       tipo = tipo_da_chamada(no); break;
            case TipoExpressao::Operacao:      tipo = tipo_da_operacao(no); break;
            case TipoExpressao::Atribuicao:    tipo = tipo_da_atribuicao(no); break;
        }
        no->tipo = tipo;
        return tipo;
    }

    // Nome sozinho: "x" (int) ou "a" (o vetor inteiro, que só pode ser
    // passado como argumento para um parâmetro int[]).
    TipoDado tipo_da_variavel(NoArvore* no) {
        Simbolo* simbolo = resolver_nome(no);
        if (simbolo == nullptr) return TipoDado::Erro;

        if (simbolo->categoria == CategoriaSimbolo::Funcao) {
            erro_semantico(no->linha, std::format(
                "'{}' é uma função e só pode ser usada numa chamada, como {}(...)", no->nome, no->nome));
            return TipoDado::Erro;
        }
        return simbolo->tipo;  // int, int[] ou Erro (variável declarada como void)
    }

    // "a[i]": a precisa ser um vetor, e o índice i precisa ser int.
    TipoDado tipo_do_vetor_indexado(NoArvore* no) {
        Simbolo* simbolo = resolver_nome(no);
        const TipoDado tipo_do_indice = analisar_expressao(no->filho[0]);
        if (simbolo == nullptr) return TipoDado::Erro;

        if (simbolo->categoria == CategoriaSimbolo::Funcao) {
            erro_semantico(no->linha, std::format("'{}' é uma função e não pode ser indexada", no->nome));
            return TipoDado::Erro;
        }
        if (simbolo->tipo == TipoDado::Erro) return TipoDado::Erro;  // erro já avisado na declaração
        if (simbolo->tipo != TipoDado::VetorInteiro) {
            erro_semantico(no->linha, std::format(
                "'{}' não é um vetor e não pode ser indexado (foi declarado como {} na linha {})",
                no->nome, nome_do_tipo(simbolo->tipo), simbolo->linha_da_declaracao));
            return TipoDado::Erro;
        }

        exigir_inteiro(tipo_do_indice, no->filho[0], std::format("o índice do vetor '{}'", no->nome));
        // Um elemento do vetor é sempre int, mesmo se o índice teve erro
        // (o erro do índice já foi avisado e não deve se espalhar).
        return TipoDado::Inteiro;
    }

    TipoDado tipo_da_chamada(NoArvore* no) {
        Simbolo* simbolo = resolver_nome(no);
        for (NoArvore* argumento = no->filho[0]; argumento != nullptr; argumento = argumento->irmao) {
            analisar_expressao(argumento);
        }

        if (simbolo == nullptr || simbolo->categoria != CategoriaSimbolo::Funcao) {
            return TipoDado::Erro;
        }
        return simbolo->tipo;  // o tipo da chamada é o tipo de retorno: int ou void
    }

    // + - * / < <= > >= == != : os dois operandos precisam ser int.
    TipoDado tipo_da_operacao(NoArvore* no) {
        const TipoDado esquerdo = analisar_expressao(no->filho[0]);
        const TipoDado direito = analisar_expressao(no->filho[1]);
        const std::string operador = texto_do_operador(no->operador);

        exigir_inteiro(esquerdo, no->filho[0], std::format("o operando esquerdo de '{}'", operador));
        exigir_inteiro(direito, no->filho[1], std::format("o operando direito de '{}'", operador));

        // O resultado é sempre int, inclusive nas comparações (0 ou 1), porque
        // o C- não tem tipo booleano. Mesmo com operando errado o resultado
        // continua int, para o erro não se repetir nas operações de fora.
        return TipoDado::Inteiro;
    }

    // "v = e": v precisa ser um int (variável ou elemento de vetor) e e
    // precisa ser int. A atribuição também é uma expressão, de tipo int
    // (por isso "a = b = 3" é válido).
    TipoDado tipo_da_atribuicao(NoArvore* no) {
        NoArvore* destino = no->filho[0];
        const TipoDado tipo_do_destino = analisar_expressao(destino);
        const TipoDado tipo_do_valor = analisar_expressao(no->filho[1]);

        if (tipo_do_destino == TipoDado::VetorInteiro) {
            erro_semantico(no->linha, std::format(
                "não é possível atribuir ao vetor '{}' inteiro; atribua a um elemento, como {}[i] = ...",
                destino->nome, destino->nome));
        }
        exigir_inteiro(tipo_do_valor, no->filho[1], std::format("o valor atribuído a '{}'", destino->nome));
        return TipoDado::Inteiro;
    }

    // Confere se o tipo encontrado é int. O tipo Erro é aceito em silêncio:
    // ele indica que o problema daquela expressão já foi avisado antes.
    void exigir_inteiro(TipoDado tipo, const NoArvore* expressao, const std::string& o_que) {
        if (tipo == TipoDado::Inteiro || tipo == TipoDado::Erro) return;
        erro_semantico(expressao->linha, std::format(
            "{} deve ser int, mas é {}", o_que, descrever_tipo_encontrado(expressao, tipo)));
    }

    // Explica o tipo errado com uma dica, nos dois casos mais comuns.
    static std::string descrever_tipo_encontrado(const NoArvore* expressao, TipoDado tipo) {
        if (tipo == TipoDado::Void && expressao->expressao == TipoExpressao::Chamada) {
            return std::format("void (a função '{}' não devolve valor)", expressao->nome);
        }
        if (tipo == TipoDado::VetorInteiro && expressao->expressao == TipoExpressao::Variavel) {
            return std::format("int[] ('{}' é um vetor; use um elemento, como {}[i])",
                               expressao->nome, expressao->nome);
        }
        return nome_do_tipo(tipo);
    }

    // Procura o nome usado no nó (do escopo atual para fora) e anota o nó com
    // o símbolo encontrado. Se não achar, avisa uma vez por função e devolve
    // nullptr; quem chama trata o tipo como Erro.
    Simbolo* resolver_nome(NoArvore* no) {
        Simbolo* simbolo = tabela.buscar(no->nome);
        if (simbolo == nullptr) {
            if (nao_declarados_avisados.insert(no->nome).second) {
                if (no->expressao == TipoExpressao::Chamada) {
                    erro_semantico(no->linha, std::format("a função '{}' não foi declarada", no->nome));
                } else if (no->expressao == TipoExpressao::VetorIndexado) {
                    erro_semantico(no->linha, std::format("o vetor '{}' não foi declarado", no->nome));
                } else {
                    erro_semantico(no->linha, std::format("a variável '{}' não foi declarada", no->nome));
                }
            }
            return nullptr;
        }

        no->simbolo = simbolo;
        // Guarda a linha do uso (sem repetir a mesma linha seguida).
        if (simbolo->linhas_de_uso.empty() || simbolo->linhas_de_uso.back() != no->linha) {
            simbolo->linhas_de_uso.push_back(no->linha);
        }
        return simbolo;
    }
};

} // namespace

bool analisar_semanticamente(NoArvore* raiz, TabelaSimbolos& tabela) {
    const int erros_antes = quantidade_de_erros(Etapa::Semantica);

    AnalisadorSemantico analisador(tabela);
    analisador.analisar_programa(raiz);

    return quantidade_de_erros(Etapa::Semantica) == erros_antes;
}
