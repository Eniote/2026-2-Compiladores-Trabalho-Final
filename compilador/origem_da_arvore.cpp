#include "origem_da_arvore.h"

#include <filesystem>
#include <format>
#include <iostream>
#include <vector>

#include "arvores_gerador.h"
#include "arvores_semantico.h"
#include "erros.h"

namespace {

// Um .cm que tem árvore montada à mão, com o caminho completo.
struct ProgramaComArvore {
    std::string caminho;
    NoArvore* (*montar)();
};

std::vector<ProgramaComArvore> programas_com_arvore() {
    std::vector<ProgramaComArvore> programas;
    for (const ArvoreMontada& arvore : arvores_do_semantico()) {
        programas.push_back({std::string(PASTA_TESTES_SEMANTICO) + "/" + arvore.arquivo, arvore.montar});
    }
    for (const ArvoreMontada& arvore : arvores_do_gerador()) {
        programas.push_back({std::string(PASTA_TESTES_GERADOR) + "/" + arvore.arquivo, arvore.montar});
    }
    return programas;
}

// "pasta/gcd.cm", "gcd.cm" e "gcd" viram "gcd".
std::string nome_do_programa(const std::string& caminho) {
    return std::filesystem::path(caminho).stem().string();
}

const ProgramaComArvore* buscar_programa(const std::vector<ProgramaComArvore>& programas,
                                         const std::string& caminho_ou_nome) {
    const std::string nome = nome_do_programa(caminho_ou_nome);
    for (const ProgramaComArvore& programa : programas) {
        if (nome_do_programa(programa.caminho) == nome) return &programa;
    }
    return nullptr;
}

std::string listar_nomes(const std::vector<ProgramaComArvore>& programas) {
    std::string nomes;
    for (const ProgramaComArvore& programa : programas) {
        nomes += (nomes.empty() ? "" : ", ") + nome_do_programa(programa.caminho);
    }
    return nomes;
}

} // namespace

std::string localizar_fonte(const std::string& argumento) {
    if (std::filesystem::exists(argumento)) return argumento;

    const std::vector<ProgramaComArvore> programas = programas_com_arvore();
    if (const ProgramaComArvore* programa = buscar_programa(programas, argumento)) {
        return programa->caminho;
    }
    return argumento;  // não existe: o driver avisa que não conseguiu abrir
}

NoArvore* obter_arvore(const std::string& caminho_do_fonte) {
    const std::vector<ProgramaComArvore> programas = programas_com_arvore();
    const ProgramaComArvore* programa = buscar_programa(programas, caminho_do_fonte);
    const std::string nome = nome_do_programa(caminho_do_fonte);

    if (programa == nullptr) {
        reportar_erro(Etapa::Sintatica, 0, std::format(
            "o parser ainda não está ligado e não há árvore montada à mão para '{}' (há para: {})",
            nome, listar_nomes(programas)));
        return nullptr;
    }

    // A árvore não muda se o .cm for editado; o aviso deixa isso claro.
    std::cout << "aviso: o parser ainda não está ligado; usando a árvore montada à mão de " << nome << ".cm\n";
    return programa->montar();
}
