# Integração do parser ao compilador

Como o léxico e o sintático (`with_lexer/`) entregam a árvore ao resto do compilador (semântico, geração de MIPS, execução no MARS). São duas coisas: o parser **monta a árvore no formato do contrato** e **reporta os erros pelo `erros.h`**.

**Sumário:** [Onde o parser se liga](#1-onde-o-parser-se-liga) · [O que entregar](#2-o-que-o-parser-entrega) · [A linha de cada nó](#3-a-linha-de-cada-nó) · [Regra → nó](#4-cada-regra-da-gramática-e-o-nó-que-ela-monta) · [Erros](#5-erros-léxicos-e-sintáticos) · [Como conferir](#6-como-conferir)

## 1. Onde o parser se liga

Num lugar só: a função `obter_arvore` do [`origem_da_arvore.cpp`](origem_da_arvore.cpp), que chama o parser pelo [`with_lexer/sintatico.h`](../with_lexer/sintatico.h):

```cpp
NoArvore* obter_arvore(const std::string& caminho_do_fonte) {
    FILE* arquivo = std::fopen(caminho_do_fonte.c_str(), "r");
    if (arquivo == nullptr) return nullptr;  // o main.cpp já confere antes se o arquivo abre
    NoArvore* raiz = analisar_sintaticamente(arquivo);
    std::fclose(arquivo);
    return raiz;
}
```

`analisar_sintaticamente`, no fim do `sintatico.y`, recomeça o léxico no arquivo (`yyrestart`, linha 1), chama o `yyparse()` e devolve a raiz que a regra `program` guardou, ou `nullptr` se houve erro de sintaxe. O `main.cpp` não depende do Flex nem do Bison: ele carrega o código-fonte para as mensagens, chama o `compilar()` e só gera o código se não houve erro em nenhuma etapa.

O Flex e o Bison rodam pelo CMake (`flex_target` e `bison_target` no [`with_lexer/CMakeLists.txt`](../with_lexer/CMakeLists.txt)), gerando `lexer.cpp`, `sintatico.tab.cpp` e `sintatico.tab.h` na pasta de build. Eles formam a biblioteca `sintatico_lib`, ligada ao executável `compilador`.

## 2. O que o parser entrega

A raiz é a lista de declarações do programa, com nós do tipo `NoArvore` definidos em [`semantico/arvore.h`](../semantico/arvore.h). O contrato (que campo cada nó usa) está explicado no [README do semântico](../semantico/README.md#contrato-da-árvore-sintática). Em resumo:

- Os nós são criados com `novo_no_declaracao`, `novo_no_comando` e `novo_no_expressao`, que já recebem a linha.
- As listas (declarações, parâmetros, comandos, argumentos) são encadeadas com `adicionar_irmao`.
- O `arvore.h` usa `std::string`, então o código gerado pelo Bison é compilado como **C++**. O `arvore.h` entra pelo `%code requires`, para o `sintatico.tab.h` (incluído pelo léxico) conhecer os tipos do `%union`.
- No `%union`, além de `NoArvore *node`, ficam o texto do `ID` (`str`), o valor do `NUM` (`num`), o `TipoDado` do `type_specifier` (`type`) e o `Operador` do `relop`/`addop`/`mulop` (`op`).
- O léxico copia o texto do `ID` com `strdup`; a ação guarda o nome no nó e libera a cópia (`tomar_nome`).

## 3. A linha de cada nó

Todo nó precisa da linha: ela aparece nas mensagens de erro (`[Semântico] linha 11: ...`, com a linha do código e o `^^^^` embaixo) e nos comentários do `.asm`.

Usar o `yylineno` na hora da redução nem sempre daria a linha certa: quando a regra de uma função é reduzida, o léxico já está no `}` do fim dela. Por isso o parser usa as **posições do Bison** (`%locations`). Antes de cada token, o `lexer.l` guarda no `yylloc` a linha e a coluna em que ele começa (`YY_USER_ACTION`, que chama `marcar_posicao`), e cada símbolo da regra ganha a sua posição em `@1`, `@2`... Por exemplo, a linha do `ID` de uma declaração é `@2.first_line`. A coluna serve para o `^^^^` dos erros léxicos e sintáticos.

## 4. Cada regra da gramática e o nó que ela monta

Os nomes das regras são os do apêndice A do Louden (os mesmos do `sintatico.y`). `L(n)` é a linha do n-ésimo símbolo (`@n.first_line`).

| Regra | O que `$$` vira |
|---|---|
| `program → declaration_list` | `raiz_da_arvore = $1` |
| `declaration_list → declaration_list declaration` | `adicionar_irmao($1, $2)` |
| `declaration_list → declaration` | `$1` |
| `declaration → var_declaration \| fun_declaration` | `$1` |
| `var_declaration → type_specifier ID ;` | `novo_no_declaracao(Variavel, L(2))`, `nome = $2`, `tipo_declarado = $1` |
| `var_declaration → type_specifier ID [ NUM ] ;` | `novo_no_declaracao(Vetor, L(2))`, `nome = $2`, `tipo_declarado = $1`, `valor = $4` |
| `type_specifier → int \| void` | `TipoDado::Inteiro` ou `TipoDado::Void` |
| `fun_declaration → type_specifier ID ( params ) compound_stmt` | `novo_no_declaracao(Funcao, L(2))`, `nome = $2`, `tipo_declarado = $1`, `filho[0] = $4`, `filho[1] = $6` |
| `params → param_list` | `$1` |
| `params → void` | `nullptr` |
| `param_list → param_list , param` | `adicionar_irmao($1, $3)` |
| `param_list → param` | `$1` |
| `param → type_specifier ID` | `novo_no_declaracao(Parametro, L(2))`, `nome`, `tipo_declarado` |
| `param → type_specifier ID [ ]` | `novo_no_declaracao(ParametroVetor, L(2))`, `nome`, `tipo_declarado` |
| `compound_stmt → { local_declarations statement_list }` | `novo_no_comando(Composto, L(1))`, `filho[0] = $2`, `filho[1] = $3` |
| `local_declarations → local_declarations var_declaration` | `adicionar_irmao($1, $2)` |
| `local_declarations → vazio` | `nullptr` |
| `statement_list → statement_list statement` | `adicionar_irmao($1, $2)` (aceita `nullptr` do `;`) |
| `statement_list → vazio` | `nullptr` |
| `statement → expression_stmt \| compound_stmt \| selection_stmt \| iteration_stmt \| return_stmt` | `$1` |
| `expression_stmt → expression ;` | `$1` (o comando é o próprio nó da expressão) |
| `expression_stmt → ;` | `nullptr` (o comando vazio não gera nó) |
| `selection_stmt → if ( expression ) statement` | `novo_no_comando(Se, L(1))`, `filho[0] = $3`, `filho[1] = $5` |
| `selection_stmt → if ( expression ) statement else statement` | o mesmo, com `filho[2] = $7` |
| `iteration_stmt → while ( expression ) statement` | `novo_no_comando(Enquanto, L(1))`, `filho[0] = $3`, `filho[1] = $5` |
| `return_stmt → return ;` | `novo_no_comando(Retorno, L(1))` |
| `return_stmt → return expression ;` | o mesmo, com `filho[0] = $2` |
| `expression → var = expression` | `novo_no_expressao(Atribuicao, L(1))`, `filho[0] = $1`, `filho[1] = $3` |
| `expression → simple_expression` | `$1` |
| `var → ID` | `novo_no_expressao(Variavel, L(1))`, `nome = $1` |
| `var → ID [ expression ]` | `novo_no_expressao(VetorIndexado, L(1))`, `nome = $1`, `filho[0] = $3` |
| `simple_expression → additive_expression relop additive_expression` | `novo_no_expressao(Operacao, L(2))`, `operador = $2`, `filho[0] = $1`, `filho[1] = $3` |
| `simple_expression → additive_expression` | `$1` |
| `relop → <= \| < \| > \| >= \| == \| !=` | `MenorIgual`, `Menor`, `Maior`, `MaiorIgual`, `Igual`, `Diferente` |
| `additive_expression → additive_expression addop term` | `Operacao`, como no `relop` |
| `additive_expression → term` | `$1` |
| `addop → + \| -` | `Soma`, `Subtracao` |
| `term → term mulop factor` | `Operacao`, como no `relop` |
| `term → factor` | `$1` |
| `mulop → * \| /` | `Multiplicacao`, `Divisao` |
| `factor → ( expression )` | `$2` (os parênteses não geram nó) |
| `factor → var \| call` | `$1` |
| `factor → NUM` | `novo_no_expressao(Constante, L(1))`, `valor = $1` |
| `call → ID ( args )` | `novo_no_expressao(Chamada, L(1))`, `nome = $1`, `filho[0] = $3` |
| `args → arg_list` | `$1` |
| `args → vazio` | `nullptr` |
| `arg_list → arg_list , expression` | `adicionar_irmao($1, $3)` |
| `arg_list → expression` | `$1` |

Exemplo de duas ações do `sintatico.y`:

```
program:
    declaration_list { raiz_da_arvore = $1; $$ = $1; }
    ;

var_declaration:
    type_specifier T_ID ';' {
        $$ = novo_no_declaracao(TipoDeclaracao::Variavel, @2.first_line);
        $$->tipo_declarado = $1;
        $$->nome = tomar_nome($2);
    }
```

## 5. Erros léxicos e sintáticos

Todas as etapas usam o mesmo módulo de erros, [`semantico/erros.h`](../semantico/erros.h), para as mensagens terem o mesmo formato e entrarem no resumo do fim:

```cpp
void reportar_erro(Etapa etapa, int linha, const std::string& mensagem,
                   const std::string& trecho = "", int coluna = 0);
```

O `trecho` é marcado com `^^^^` embaixo da linha do código, a partir da `coluna` em que o token começa (que vem do `yylloc`).

**Léxico** (`lexer.l`): um caractere que não pertence ao C- (uma letra acentuada conta como um só) e um comentário que chega ao fim do arquivo sem o `*/`. O léxico avisa e continua lendo.

```
[Léxico] linha 2: caractere inválido '$'
     2 |     int total$;
       |              ^
```

**Sintático** (`sintatico.y`): com `%define parse.error custom`, a mensagem é montada em `yyreport_syntax_error`, em português. Ela diz o que era esperado (quando são até 4 tokens) e marca o token encontrado no lugar. Os tokens têm apelidos (`T_IF "if"`, `T_LTE "<="`...) para aparecerem na mensagem como no código.

```
[Sintático] linha 2: era esperado ';' antes de 'else'
     2 |     if (a == 0) return 1 else return a;
       |                          ^^^^
```

Quando muita coisa caberia ali, a mensagem diz só que o token não era esperado (`'x' não era esperado aqui`), ou que `o arquivo terminou antes do fim do programa`. O parser para no primeiro erro de sintaxe.

Se houve erro léxico ou sintático, o `compilar()` não roda o semântico (a árvore pode estar incompleta) e nenhum `.asm` é gerado. O resumo mostra a contagem por etapa: `2 erros encontrados (Léxico: 1, Sintático: 1).`

## 6. Como conferir

- O alvo **`testes_sintatico`** (`with_lexer/testes.cpp`) passa cada `.cm` de `semantico/testes/` e `gerador/testes/` pelo parser e compara a árvore, nó a nó e com as linhas, com a árvore montada à mão para o mesmo programa (`semantico/arvores_semantico.cpp` e `gerador/arvores_gerador.cpp`). Na primeira diferença, mostra os dois nós.
- O alvo **`testes_compilador`** roda o compilador inteiro nesses programas e em programas com erros léxicos e sintáticos (entre eles, o `common_files/input.txt`).
- O executável `compilador` com `--arvore` mostra a árvore que o parser montou, já anotada pelo semântico.
