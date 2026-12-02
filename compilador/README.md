# Entrega 3 – Compilador do C-

O executável **`compilador`** liga as etapas do compilador simplificado do C- num fluxo só, como o `main.c` do TINY (apêndice B do Louden): lê o programa `.cm`, obtém a árvore sintática, roda o [semântico](../semantico/README.md) e, se não houver erros, gera o assembly MIPS com o [gerador](../gerador/README.md).

```
compilador <programa.cm> [-o saida.asm]
```

- Sem `-o`, o assembly é gravado como `<nome do programa>.asm` na pasta de onde o compilador foi chamado.
- Código de saída: `0` se compilou, `1` se o programa tem erros, `2` se a linha de comando está errada (opção desconhecida, arquivo que não existe).

## Ponto de encaixe do parser

O parser (pasta `with_lexer/`) ainda não está ligado ao compilador. Para o resto do fluxo funcionar desde já, a árvore vem de um único lugar, o [`origem_da_arvore.h`](origem_da_arvore.h):

```cpp
std::string localizar_fonte(const std::string& argumento);
NoArvore* obter_arvore(const std::string& caminho_do_fonte);
```

- **Hoje:** `obter_arvore` usa uma das árvores montadas à mão para os programas de `semantico/testes/` e `gerador/testes/` (`arvores_semantico.cpp` e `arvores_gerador.cpp`), escolhida pelo nome do arquivo: `gcd.cm` usa a árvore de `validos/gcd.cm`. Como atalho, `localizar_fonte` aceita só o nome (`compilador gcd`). O compilador avisa que a árvore é a montada à mão, porque editar o `.cm` não muda essa árvore.
- **Com o parser pronto:** `obter_arvore` passa a abrir o arquivo e chamar o `yyparse()`, devolvendo a raiz que ele montou, e `localizar_fonte` devolve o próprio argumento. O `main.cpp` não muda.

```cpp
NoArvore* obter_arvore(const std::string& caminho_do_fonte) {
    yyin = fopen(caminho_do_fonte.c_str(), "r");
    yyparse();      // os erros léxicos e sintáticos vão para o reportar_erro do erros.h
    fclose(yyin);
    return raiz;    // a raiz que a ação da regra program guardou
}
```
