#include "gerador_mips.h"

#include <filesystem>
#include <format>
#include <fstream>

#include "erros.h"
#include "tabela_simbolos.h"

namespace {

// Bytes do $fp antigo e do $ra, salvos no começo de todo quadro.
constexpr int TAMANHO_DO_CONTROLE = 8;

std::string rotulo_da_funcao(const std::string& nome) { return "f_" + nome; }
std::string rotulo_do_epilogo(const std::string& nome) { return "f_" + nome + "_fim"; }

// Percorre a árvore anotada e escreve o assembly; um objeto gera um programa inteiro.
class GeradorMips {
public:
    explicit GeradorMips(std::ostream& saida) : saida(saida) {}

    void gerar_programa(const NoArvore* raiz, const std::string& nome_do_programa) {
        gerar_cabecalho(nome_do_programa);
        gerar_dados();
        gerar_inicio();
        for (const NoArvore* declaracao = raiz; declaracao != nullptr; declaracao = declaracao->irmao) {
            if (declaracao->declaracao == TipoDeclaracao::Funcao) {
                gerar_funcao(declaracao);
            }
        }
    }

private:
    std::ostream& saida;

    // ---- Escrita do assembly ----

    // Uma instrução por linha, com o mnemônico e o comentário alinhados em colunas.
    void instrucao(const std::string& mnemonico, const std::string& operandos = "",
                   const std::string& comentario = "") {
        std::string linha = operandos.empty() ? "        " + mnemonico
                                              : std::format("        {:<8}{}", mnemonico, operandos);
        if (!comentario.empty()) {
            linha = std::format("{:<40}# {}", linha, comentario);
        }
        saida << linha << "\n";
    }

    void rotulo(const std::string& nome) { saida << nome << ":\n"; }
    void comentario(const std::string& texto) { saida << "        # " << texto << "\n"; }

    // ---- Estrutura do programa ----

    void gerar_cabecalho(const std::string& nome_do_programa) {
        saida << "# Programa C- \"" << nome_do_programa << "\" compilado para MIPS.\n";
        saida << "# Para executar: java -jar Mars4_5.jar nc " << nome_do_programa << ".asm\n\n";
    }

    void gerar_dados() {
        saida << "        .data\n\n";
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
        saida << std::format("\n# ---- função {} (linha {}) ----\n", funcao.nome, no->linha);
        rotulo(rotulo_da_funcao(funcao.nome));
        gerar_prologo(funcao.tamanho_das_locais);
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
};

} // namespace

bool gerar_codigo(const NoArvore* raiz, const std::string& caminho_saida) {
    std::ofstream arquivo(caminho_saida);
    if (!arquivo) {
        reportar_erro(Etapa::GeracaoCodigo, 0,
                      std::format("não foi possível criar o arquivo de saída '{}'", caminho_saida));
        return false;
    }

    GeradorMips gerador(arquivo);
    gerador.gerar_programa(raiz, std::filesystem::path(caminho_saida).stem().string());
    return true;
}
