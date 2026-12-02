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

## Testes

O alvo **`testes_compilador`** roda o executável `compilador` em cada programa, como um usuário rodaria, e confere o código de saída e trechos da saída (`--saidas` mostra a saída de cada caso):

| Casos | O que confere |
|---|---|
| `gcd`, `ordenacao`, `precedencia`, `tabuada`, `funcoes`, `vetores` | compila (código 0) e a saída no MARS, com entradas fixas |
| `escopos`, o caminho completo de um `.cm` | compila (código 0) |
| `divisao_por_zero`, `indice_fora_do_vetor` | erro de execução: a mensagem com a linha do C- e o `^^^^`, o resumo e o código 1 |
| os 11 programas de `semantico/testes/erros/` | a quantidade de erros semânticos no resumo, o código 1 e que o `.asm` não foi gerado |
| `.cm` sem árvore montada, `-o` numa pasta que não existe | o erro da etapa (sintático, geração de código) e o código 1 |
| sem argumentos, opção desconhecida, arquivo que não existe | a explicação e o código 2 |

As mensagens de cada erro semântico são conferidas uma a uma pelo `testes_semantico`; aqui o foco é o fluxo do compilador inteiro. Sem o Java, os casos que executam no MARS são pulados.

## Uso de IA

Os casos de teste do compilador (`testes.cpp`) foram gerados com IA e **revisados pelos integrantes do grupo**. Os detalhes estão na seção "Disclamer de Uso de IA" do [README principal](../README.md).
