#include "compilador.h"

#include "analisador_semantico.h"
#include "erros.h"

namespace {

void imprimir_titulo(const std::string& titulo, std::ostream& saida) {
    saida << "\n== " << titulo << " ==\n\n";
}

// Mostra o resumo dos erros e diz se a geração de código vai acontecer.
bool imprimir_resultado(std::ostream& saida) {
    imprimir_titulo("Resultado", saida);
    imprimir_resumo_de_erros(saida);

    const bool sem_erros = quantidade_de_erros() == 0;
    if (sem_erros) {
        saida << "O programa está correto e pode seguir para a geração de código.\n";
    } else {
        saida << "Como houve erros, o código MIPS não será gerado.\n";
    }
    return sem_erros;
}

} // namespace

bool compilar(NoArvore* raiz, TabelaSimbolos& tabela, const OpcoesDoCompilador& opcoes, std::ostream& saida) {
    // Com erro léxico ou sintático a árvore pode estar incompleta e geraria erros falsos.
    if (quantidade_de_erros(Etapa::Lexica) > 0 || quantidade_de_erros(Etapa::Sintatica) > 0) {
        if (!opcoes.mostrar_relatorio) return false;
        saida << "\nA análise semântica não foi executada porque houve erros léxicos ou sintáticos.\n";
        return imprimir_resultado(saida);
    }

    if (opcoes.mostrar_relatorio) imprimir_titulo("Análise semântica", saida);
    const bool sem_erros_semanticos = analisar_semanticamente(raiz, tabela);
    // Os erros já foram mostrados durante a análise (pelo erros.h).
    if (sem_erros_semanticos && opcoes.mostrar_relatorio) {
        saida << "Nenhum erro semântico.\n";
    }

    if (opcoes.mostrar_tabela) {
        imprimir_titulo("Tabela de símbolos", saida);
        tabela.imprimir(saida);
    }
    if (opcoes.mostrar_arvore) {
        imprimir_titulo("Árvore sintática anotada", saida);
        imprimir_arvore(raiz, saida);
    }

    if (!opcoes.mostrar_relatorio) return quantidade_de_erros() == 0;
    return imprimir_resultado(saida);
}
