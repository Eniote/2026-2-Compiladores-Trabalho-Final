#include "gerador_mips.h"

#include <filesystem>
#include <format>
#include <fstream>
#include <set>

#include "erros.h"
#include "tabela_simbolos.h"

namespace {

// Bytes do $fp antigo e do $ra, salvos no começo de todo quadro.
constexpr int TAMANHO_DO_CONTROLE = 8;

// Prefixos nos rótulos evitam colisão com mnemônicos do MIPS (uma variável chamada "b" ou "add").
std::string rotulo_da_global(const std::string& nome) { return "g_" + nome; }
std::string rotulo_da_funcao(const std::string& nome) { return "f_" + nome; }
std::string rotulo_do_epilogo(const std::string& nome) { return "f_" + nome + "_fim"; }
std::string rotulo_do_nome(const std::string& nome) { return "nome_" + nome; }

// Endereço de uma variável int: o rótulo na área global, ou relativo ao $fp do quadro atual.
//   parâmetro: $fp + 8 + deslocamento  (acima do $ra e do $fp antigo)
//   local:     $fp - (deslocamento + tamanho)
std::string endereco(const Simbolo& variavel) {
    switch (variavel.armazenamento) {
        case Armazenamento::Global:    return rotulo_da_global(variavel.nome);
        case Armazenamento::Parametro: return std::format("{}($fp)", TAMANHO_DO_CONTROLE + variavel.deslocamento);
        case Armazenamento::Local:     return std::format("-{}($fp)", variavel.deslocamento + variavel.tamanho);
        case Armazenamento::Nenhum:    break;
    }
    return "?";
}

// Percorre a árvore anotada e escreve o assembly; um objeto gera um programa inteiro.
class GeradorMips {
public:
    explicit GeradorMips(std::ostream& saida) : saida(saida) {}

    void gerar_programa(const NoArvore* raiz, const std::string& nome_do_programa) {
        gerar_cabecalho(nome_do_programa);
        gerar_dados(raiz);
        gerar_inicio();
        for (const NoArvore* declaracao = raiz; declaracao != nullptr; declaracao = declaracao->irmao) {
            if (declaracao->declaracao == TipoDeclaracao::Funcao) {
                gerar_funcao(declaracao);
            }
        }
        gerar_rotinas_de_erro();
    }

    int instrucoes_escritas() const { return quantidade_de_instrucoes; }

private:
    std::ostream& saida;
    int ultima_linha_comentada = 0;
    int contador_de_rotulos = 0;
    int quantidade_de_instrucoes = 0;
    const Simbolo* funcao_atual = nullptr;  // o return precisa saber para qual epílogo pular

    // O que as rotinas de erro do fim do programa precisam incluir.
    bool usa_divisao = false;
    std::set<std::string> vetores_verificados;

    // ---- Escrita do assembly ----

    // Uma instrução por linha, com o mnemônico e o comentário alinhados em colunas.
    void instrucao(const std::string& mnemonico, const std::string& operandos = "",
                   const std::string& comentario = "") {
        quantidade_de_instrucoes++;
        std::string linha = operandos.empty() ? "        " + mnemonico
                                              : std::format("        {:<8}{}", mnemonico, operandos);
        if (!comentario.empty()) {
            linha = std::format("{:<40}# {}", linha + " ", comentario);
        }
        saida << linha << "\n";
    }

    void rotulo(const std::string& nome) { saida << nome << ":\n"; }
    void comentario(const std::string& texto) { saida << "        # " << texto << "\n"; }

    // Antes do código de cada linha do C-, mostra a linha original (uma vez só, mesmo com vários comandos nela).
    void comentar_linha(int linha) {
        if (linha == ultima_linha_comentada) return;
        ultima_linha_comentada = linha;
        saida << std::format("\n        # linha {}: {}\n", linha, linha_do_codigo_fonte(linha));
    }

    // ---- Estrutura do programa ----

    void gerar_cabecalho(const std::string& nome_do_programa) {
        saida << "# Programa C- \"" << nome_do_programa << "\" compilado para MIPS.\n";
        saida << "# Para executar, na raiz do repositório:\n";
        // O .asm pode estar em gerador/saidas ou onde o compilador o gravou; por isso o caminho é genérico.
        saida << "#   java -jar gerador/ferramentas/Mars4_5.jar nc caminho/para/" << nome_do_programa << ".asm\n\n";
    }

    // As globais ficam no .data, cada uma com o seu rótulo, começando com zero.
    void gerar_dados(const NoArvore* raiz) {
        saida << "        .data\n";
        for (const NoArvore* declaracao = raiz; declaracao != nullptr; declaracao = declaracao->irmao) {
            if (declaracao->declaracao == TipoDeclaracao::Variavel) {
                saida << std::format("{:<40}# int {} (linha {})\n",
                                     rotulo_da_global(declaracao->nome) + ": .word 0",
                                     declaracao->nome, declaracao->linha);
            } else if (declaracao->declaracao == TipoDeclaracao::Vetor) {
                saida << std::format("{:<40}# int {}[{}] (linha {})\n",
                                     std::format("{}: .space {}", rotulo_da_global(declaracao->nome),
                                                 declaracao->simbolo->tamanho),
                                     declaracao->nome, declaracao->valor, declaracao->linha);
            }
        }
        saida << "\n";
    }

    // O MARS começa pela primeira instrução do .text: chama a main e depois encerra.
    void gerar_inicio() {
        saida << "        .text\n";
        rotulo("inicio");
        instrucao("jal", rotulo_da_funcao("main"), "executa o programa");
        instrucao("li", "$v0, 10", "syscall 10: encerra a execução");
        instrucao("syscall");
    }

    void gerar_funcao(const NoArvore* no) {
        const Simbolo& funcao = *no->simbolo;
        funcao_atual = &funcao;
        saida << std::format("\n# ---- função {} (linha {}) ----\n", funcao.nome, no->linha);
        rotulo(rotulo_da_funcao(funcao.nome));
        gerar_prologo(funcao.tamanho_das_locais);
        gerar_comando(no->filho[1]);
        saida << "\n";
        rotulo(rotulo_do_epilogo(funcao.nome));
        gerar_epilogo();
    }

    // Monta o quadro: salva $ra e o $fp antigo, aponta $fp para eles e reserva as locais.
    void gerar_prologo(int tamanho_das_locais) {
        comentario("prólogo");
        instrucao("addiu", std::format("$sp, $sp, -{}", TAMANHO_DO_CONTROLE), "espaço para $ra e $fp antigo");
        instrucao("sw", "$ra, 4($sp)", "salva o endereço de retorno");
        instrucao("sw", "$fp, 0($sp)", "salva o $fp de quem chamou");
        instrucao("move", "$fp, $sp", "$fp aponta para o quadro desta função");
        if (tamanho_das_locais > 0) {
            instrucao("addiu", std::format("$sp, $sp, -{}", tamanho_das_locais),
                      std::format("reserva {} bytes para as locais", tamanho_das_locais));
        }
    }

    // Desfaz o prólogo na ordem inversa e volta para quem chamou.
    void gerar_epilogo() {
        comentario("epílogo");
        instrucao("move", "$sp, $fp", "descarta as locais");
        instrucao("lw", "$fp, 0($sp)", "restaura o $fp de quem chamou");
        instrucao("lw", "$ra, 4($sp)", "restaura o endereço de retorno");
        instrucao("addiu", std::format("$sp, $sp, {}", TAMANHO_DO_CONTROLE), "libera $ra e $fp antigo");
        instrucao("jr", "$ra", "volta para quem chamou");
    }

    // ---- Comandos ----

    void gerar_lista_de_comandos(const NoArvore* lista) {
        for (const NoArvore* comando = lista; comando != nullptr; comando = comando->irmao) {
            gerar_comando(comando);
        }
    }

    void gerar_comando(const NoArvore* no) {
        if (no == nullptr) return;
        if (no->tipo_no == TipoNo::Expressao) {
            // Comando "e;": calcula e e descarta o valor.
            comentar_linha(no->linha);
            gerar_expressao(no);
            return;
        }
        switch (no->comando) {
            case TipoComando::Composto:
                // As declarações do bloco já têm lugar no quadro; só os comandos geram código.
                gerar_lista_de_comandos(no->filho[1]);
                break;
            case TipoComando::Se:
                gerar_se(no);
                break;
            case TipoComando::Enquanto:
                gerar_enquanto(no);
                break;
            case TipoComando::Retorno:
                gerar_retorno(no);
                break;
        }
    }

    // return e;  o valor vai em $v0 e o controle pula para o epílogo da função.
    void gerar_retorno(const NoArvore* no) {
        comentar_linha(no->linha);
        if (no->filho[0] != nullptr) {
            gerar_expressao(no->filho[0]);
            instrucao("move", "$v0, $t0", "valor de retorno");
        }
        instrucao("j", rotulo_do_epilogo(funcao_atual->nome), "sai da função");
    }

    // if (c) s1 else s2:  c; se c == 0 pula para o senão; s1; pula o senão; senão: s2; fim.
    // Cada if e cada while ganha um número, para os seus rótulos não se repetirem no programa.
    void gerar_se(const NoArvore* no) {
        comentar_linha(no->linha);
        const int numero = ++contador_de_rotulos;
        const std::string senao = std::format("L_senao_{}", numero);
        const std::string fim = std::format("L_fim_se_{}", numero);
        const bool tem_senao = no->filho[2] != nullptr;

        gerar_expressao(no->filho[0]);
        instrucao("beq", "$t0, $zero, " + (tem_senao ? senao : fim), "condição falsa: pula o então");
        gerar_comando(no->filho[1]);
        if (tem_senao) {
            instrucao("j", fim, "fim do então: pula o senão");
            rotulo(senao);
            gerar_comando(no->filho[2]);
        }
        rotulo(fim);
    }

    // while (c) s:  início: c; se c == 0 sai do laço; s; volta para o início.
    void gerar_enquanto(const NoArvore* no) {
        comentar_linha(no->linha);
        const int numero = ++contador_de_rotulos;
        const std::string inicio = std::format("L_enquanto_{}", numero);
        const std::string fim = std::format("L_fim_enquanto_{}", numero);

        rotulo(inicio);
        gerar_expressao(no->filho[0]);
        instrucao("beq", "$t0, $zero, " + fim, "condição falsa: sai do laço");
        gerar_comando(no->filho[1]);
        instrucao("j", inicio, "volta para testar a condição");
        rotulo(fim);
    }

    // ---- Expressões ----

    // Gera o código que deixa o valor da expressão em $t0.
    void gerar_expressao(const NoArvore* no) {
        switch (no->expressao) {
            case TipoExpressao::Constante:
                instrucao("li", std::format("$t0, {}", no->valor), "constante");
                break;
            case TipoExpressao::Variavel:
                if (no->simbolo->tipo == TipoDado::VetorInteiro) {
                    // O vetor inteiro só aparece como argumento: passa o endereço, não os valores.
                    carregar_base_do_vetor("$t0", *no->simbolo);
                } else {
                    instrucao("lw", "$t0, " + endereco(*no->simbolo), "valor de " + no->nome);
                }
                break;
            case TipoExpressao::VetorIndexado:
                gerar_endereco_do_elemento(no);
                instrucao("lw", "$t0, 0($t0)", "valor de " + no->nome + "[índice]");
                break;
            case TipoExpressao::Operacao:
                gerar_operacao(no);
                break;
            case TipoExpressao::Atribuicao:
                gerar_atribuicao(no);
                break;
            case TipoExpressao::Chamada:
                gerar_chamada(no);
                break;
        }
    }

    // O índice (em $t0) precisa estar entre 0 e elementos - 1. Só dá para conferir nos vetores declarados:
    // o parâmetro int a[] recebe só o endereço, sem o tamanho.
    void gerar_verificacao_do_indice(const NoArvore* no) {
        const Simbolo& vetor = *no->simbolo;
        if (vetor.elementos == 0) return;
        vetores_verificados.insert(vetor.nome);
        instrucao("li", std::format("$a1, {}", no->linha), "linha do C-, para a mensagem de erro");
        instrucao("li", std::format("$a2, {}", vetor.elementos), "elementos de " + vetor.nome);
        instrucao("la", "$a3, " + rotulo_do_nome(vetor.nome), "nome do vetor, para a mensagem de erro");
        instrucao("bltz", "$t0, erro_indice_fora_do_vetor", "índice < 0");
        instrucao("bge", "$t0, $a2, erro_indice_fora_do_vetor", "índice >= elementos");
    }

    // ---- Erros em tempo de execução ----

    // Rotinas que o código acima chama quando encontra um erro: mostram a mensagem e encerram com código 1.
    // Ficam no fim do programa, num segundo .data/.text, e só aparecem se algum teste precisar delas.
    // As mensagens são só ASCII porque o MARS imprime cada byte da string como um caractere (acentos saem trocados).
    void gerar_rotinas_de_erro() {
        if (!usa_divisao && vetores_verificados.empty()) return;

        saida << "\n# ---- erros em tempo de execução ----\n";
        saida << "        .data\n";
        saida << "msg_erro_na_linha: .asciiz \"Erro na linha \"\n";
        if (usa_divisao) {
            saida << "msg_divisao: .asciiz \": tentativa de dividir por zero\\n\"\n";
        }
        if (!vetores_verificados.empty()) {
            saida << "msg_acesso: .asciiz \": acesso a \"\n";
            saida << "msg_abre_colchete: .asciiz \"[\"\n";
            saida << "msg_fora_do_vetor: .asciiz \"], fora dos limites do vetor (de 0 a \"\n";
            saida << "msg_fecha_parentese: .asciiz \")\\n\"\n";
            for (const std::string& nome : vetores_verificados) {
                saida << std::format("{}: .asciiz \"{}\"\n", rotulo_do_nome(nome), nome);
            }
        }
        saida << "        .text\n";

        if (usa_divisao) {
            comentario_de_rotina("divisão por zero; $a1 = linha");
            rotulo("erro_divisao_por_zero");
            imprimir_texto("msg_erro_na_linha");
            imprimir_inteiro("$a1");
            imprimir_texto("msg_divisao");
            instrucao("j", "encerrar_com_erro");
        }
        if (!vetores_verificados.empty()) {
            comentario_de_rotina("índice fora do vetor; $t0 = índice, $a1 = linha, $a2 = elementos, $a3 = nome");
            rotulo("erro_indice_fora_do_vetor");
            instrucao("move", "$t1, $t0", "guarda o índice ($a0 é usado pelas syscalls)");
            imprimir_texto("msg_erro_na_linha");
            imprimir_inteiro("$a1");
            imprimir_texto("msg_acesso");
            instrucao("move", "$a0, $a3");
            instrucao("li", "$v0, 4", "syscall 4: escreve um texto");
            instrucao("syscall");
            imprimir_texto("msg_abre_colchete");
            imprimir_inteiro("$t1");
            imprimir_texto("msg_fora_do_vetor");
            instrucao("addi", "$t1, $a2, -1", "último índice válido");
            imprimir_inteiro("$t1");
            imprimir_texto("msg_fecha_parentese");
        }
        rotulo("encerrar_com_erro");
        instrucao("li", "$a0, 1", "código de saída 1: o programa terminou com erro");
        instrucao("li", "$v0, 17", "syscall 17: encerra com código");
        instrucao("syscall");
    }

    void comentario_de_rotina(const std::string& texto) { saida << "\n# " << texto << "\n"; }

    void imprimir_texto(const std::string& rotulo_do_texto) {
        instrucao("la", "$a0, " + rotulo_do_texto);
        instrucao("li", "$v0, 4", "syscall 4: escreve um texto");
        instrucao("syscall");
    }

    void imprimir_inteiro(const std::string& registrador) {
        instrucao("move", "$a0, " + registrador);
        instrucao("li", "$v0, 1", "syscall 1: escreve um inteiro");
        instrucao("syscall");
    }

    // Temporários na pilha (como no TINY): guardam um valor enquanto o outro lado da operação é calculado.
    void empilhar(const std::string& registrador, const std::string& o_que) {
        instrucao("addiu", "$sp, $sp, -4");
        instrucao("sw", registrador + ", 0($sp)", "empilha " + o_que);
    }

    void desempilhar(const std::string& registrador, const std::string& o_que) {
        instrucao("lw", registrador + ", 0($sp)", "desempilha " + o_que);
        instrucao("addiu", "$sp, $sp, 4");
    }

    // "e1 op e2": e1 vai para a pilha enquanto e2 é calculado; depois e1 volta em $t1 e o resultado fica em $t0.
    void gerar_operacao(const NoArvore* no) {
        const std::string operador = texto_do_operador(no->operador);
        gerar_expressao(no->filho[0]);
        empilhar("$t0", "o operando esquerdo de " + operador);
        gerar_expressao(no->filho[1]);
        desempilhar("$t1", "o operando esquerdo de " + operador);

        // O C- não tem booleano: as comparações deixam 1 (verdadeiro) ou 0 (falso).
        switch (no->operador) {
            case Operador::Soma:          instrucao("add", "$t0, $t1, $t0", "+"); break;
            case Operador::Subtracao:     instrucao("sub", "$t0, $t1, $t0", "-"); break;
            case Operador::Multiplicacao: instrucao("mul", "$t0, $t1, $t0", "*"); break;
            case Operador::Divisao:
                // No MIPS a divisão por zero não para o programa (o resultado fica indefinido), então testamos antes.
                usa_divisao = true;
                instrucao("li", std::format("$a1, {}", no->linha), "linha do C-, para a mensagem de erro");
                instrucao("beq", "$t0, $zero, erro_divisao_por_zero", "divisor zero: encerra com erro");
                instrucao("div", "$t1, $t0", "/: o quociente fica em lo");
                instrucao("mflo", "$t0");
                break;
            case Operador::Menor:         instrucao("slt", "$t0, $t1, $t0", "<"); break;
            case Operador::MenorIgual:    instrucao("sle", "$t0, $t1, $t0", "<="); break;
            case Operador::Maior:         instrucao("sgt", "$t0, $t1, $t0", ">"); break;
            case Operador::MaiorIgual:    instrucao("sge", "$t0, $t1, $t0", ">="); break;
            case Operador::Igual:         instrucao("seq", "$t0, $t1, $t0", "=="); break;
            case Operador::Diferente:     instrucao("sne", "$t0, $t1, $t0", "!="); break;
        }
    }

    // "v = e": calcula e, guarda em v e deixa o valor em $t0 (a atribuição também é expressão).
    void gerar_atribuicao(const NoArvore* no) {
        const NoArvore* destino = no->filho[0];
        if (destino->expressao == TipoExpressao::VetorIndexado) {
            // "a[i] = e": o endereço de a[i] espera na pilha enquanto e é calculado.
            gerar_endereco_do_elemento(destino);
            empilhar("$t0", "o endereço de " + destino->nome + "[...]");
            gerar_expressao(no->filho[1]);
            desempilhar("$t1", "o endereço de " + destino->nome + "[...]");
            instrucao("sw", "$t0, 0($t1)", destino->nome + "[...] = $t0");
            return;
        }
        gerar_expressao(no->filho[1]);
        instrucao("sw", "$t0, " + endereco(*destino->simbolo), destino->nome + " = $t0");
    }

    // Coloca em registrador o endereço do elemento 0 do vetor.
    void carregar_base_do_vetor(const std::string& registrador, const Simbolo& vetor) {
        switch (vetor.armazenamento) {
            case Armazenamento::Global:
                instrucao("la", registrador + ", " + rotulo_da_global(vetor.nome), "endereço de " + vetor.nome);
                break;
            case Armazenamento::Local:
                instrucao("addiu", std::format("{}, $fp, -{}", registrador, vetor.deslocamento + vetor.tamanho),
                          "endereço de " + vetor.nome);
                break;
            case Armazenamento::Parametro:
                // Parâmetro vetor guarda o endereço do vetor de quem chamou (passagem por referência).
                instrucao("lw", registrador + ", " + endereco(vetor), "endereço guardado em " + vetor.nome);
                break;
            case Armazenamento::Nenhum:
                break;
        }
    }

    // a[i]: deixa em $t0 o endereço base + i * 4.
    void gerar_endereco_do_elemento(const NoArvore* no) {
        gerar_expressao(no->filho[0]);
        gerar_verificacao_do_indice(no);
        instrucao("sll", "$t0, $t0, 2", "índice * 4 (cada int tem 4 bytes)");
        carregar_base_do_vetor("$t1", *no->simbolo);
        instrucao("add", "$t0, $t1, $t0", "endereço de " + no->nome + "[índice]");
    }

    // f(e1, ..., en): reserva 4n bytes, grava cada argumento na sua posição (da esquerda para a direita),
    // chama f e descarta os argumentos. O 1º argumento fica no endereço mais baixo, onde f espera $fp + 8.
    void gerar_chamada(const NoArvore* no) {
        const Simbolo& funcao = *no->simbolo;
        if (funcao.pre_definida) {
            gerar_funcao_pre_definida(no);
            return;
        }

        const int tamanho_dos_argumentos = static_cast<int>(funcao.tipos_dos_parametros.size()) * TAMANHO_INT;
        if (tamanho_dos_argumentos > 0) {
            instrucao("addiu", std::format("$sp, $sp, -{}", tamanho_dos_argumentos),
                      std::format("espaço para os argumentos de {}", funcao.nome));
        }
        int posicao = 0;
        for (const NoArvore* argumento = no->filho[0]; argumento != nullptr; argumento = argumento->irmao) {
            // Os temporários do argumento ficam abaixo de $sp e saem antes do sw, então 4i($sp) continua certo.
            gerar_expressao(argumento);
            instrucao("sw", std::format("$t0, {}($sp)", posicao * TAMANHO_INT),
                      std::format("{}º argumento", posicao + 1));
            posicao++;
        }
        instrucao("jal", rotulo_da_funcao(funcao.nome), "chama " + funcao.nome);
        if (tamanho_dos_argumentos > 0) {
            instrucao("addiu", std::format("$sp, $sp, {}", tamanho_dos_argumentos), "descarta os argumentos");
        }
        instrucao("move", "$t0, $v0", "valor devolvido por " + funcao.nome);
    }

    // input() e output(x) viram syscalls do MARS, sem chamada de função de verdade.
    void gerar_funcao_pre_definida(const NoArvore* no) {
        if (no->nome == "input") {
            instrucao("li", "$v0, 5", "syscall 5: lê um inteiro");
            instrucao("syscall");
            instrucao("move", "$t0, $v0", "valor lido");
        } else {
            gerar_expressao(no->filho[0]);
            instrucao("move", "$a0, $t0", "valor a escrever");
            instrucao("li", "$v0, 1", "syscall 1: escreve um inteiro");
            instrucao("syscall");
            instrucao("li", "$a0, 10", "'\\n'");
            instrucao("li", "$v0, 11", "syscall 11: escreve um caractere");
            instrucao("syscall");
        }
    }
};

} // namespace

bool gerar_codigo(const NoArvore* raiz, const std::string& caminho_saida, int* quantidade_de_instrucoes) {
    std::ofstream arquivo(caminho_saida);
    if (!arquivo) {
        reportar_erro(Etapa::GeracaoCodigo, 0,
                      std::format("não foi possível criar o arquivo de saída '{}'", caminho_saida));
        return false;
    }

    GeradorMips gerador(arquivo);
    gerador.gerar_programa(raiz, std::filesystem::path(caminho_saida).stem().string());
    if (quantidade_de_instrucoes != nullptr) *quantidade_de_instrucoes = gerador.instrucoes_escritas();
    return true;
}
