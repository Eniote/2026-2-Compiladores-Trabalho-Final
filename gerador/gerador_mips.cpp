#include "gerador_mips.h"

#include <filesystem>
#include <format>
#include <fstream>

#include "erros.h"
#include "tabela_simbolos.h"

namespace {

std::string rotulo_da_funcao(const std::string& nome) { return "f_" + nome; }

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
