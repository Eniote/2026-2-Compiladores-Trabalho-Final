# Como ligar o parser ao compilador

Guia para quem está fazendo o léxico e o sintático (`with_lexer/`). O resto do compilador (semântico, geração de MIPS, execução no MARS e a interface de erros) já funciona com árvores montadas à mão. Para ligar o parser, ele precisa **entregar a raiz da árvore no formato do contrato** e **reportar os erros pelo `erros.h`**. Nada mais no compilador muda.

**Sumário:** [Onde o parser se liga](#1-onde-o-parser-se-liga) · [O que entregar](#2-o-que-o-parser-entrega) · [A linha de cada nó](#3-a-linha-de-cada-nó) · [Regra → nó](#4-cada-regra-da-gramática-e-o-nó-que-ela-monta) · [Erros](#5-erros-léxicos-e-sintáticos) · [Situação atual](#6-situação-atual-do-with_lexer)

## 1. Onde o parser se liga

Num lugar só: a função `obter_arvore` do [`origem_da_arvore.cpp`](origem_da_arvore.cpp). Hoje ela escolhe uma árvore montada à mão; com o parser, ela fica assim:

```cpp
extern FILE* yyin;
int yyparse();
extern NoArvore* raiz_da_arvore;   // guardada pela ação da regra program

std::string localizar_fonte(const std::string& argumento) {
    return argumento;
}

NoArvore* obter_arvore(const std::string& caminho_do_fonte) {
    yyin = fopen(caminho_do_fonte.c_str(), "r");
    yyparse();
    fclose(yyin);
    return raiz_da_arvore;
}
```

No `compilador/CMakeLists.txt`, o executável `compilador` passa a compilar também os arquivos que o Flex e o Bison geram (com `flex_target`/`bison_target`, gerando `.cpp`). O `main.cpp` não muda: ele já carrega o código-fonte para as mensagens, chama o `compilar()` e só gera o código se não houve erro em nenhuma etapa.

## 2. O que o parser entrega

A raiz é a lista de declarações do programa, com nós do tipo `NoArvore` definidos em [`semantico/arvore.h`](../semantico/arvore.h). O contrato (que campo cada nó usa) está explicado no [README do semântico](../semantico/README.md#contrato-da-árvore-sintática). Em resumo:

- Os nós são criados com `novo_no_declaracao`, `novo_no_comando` e `novo_no_expressao`, que já recebem a linha.
- As listas (declarações, parâmetros, comandos, argumentos) são encadeadas com `adicionar_irmao`.
- O `arvore.h` usa `std::string`, então o código gerado pelo Bison precisa ser compilado como **C++**.
- No `%union`, além de `NoArvore* no`, ficam o texto do `ID`, o valor do `NUM`, o `TipoDado` do `type_specifier` e o `Operador` do `relop`/`addop`/`mulop`.

## 3. A linha de cada nó

Todo nó precisa da linha: ela aparece nas mensagens de erro (`[Semântico] linha 11: ...`, com a linha do código e o `^^^^` embaixo) e nos comentários do `.asm`.

Usar o `yylineno` na hora da redução nem sempre dá a linha certa: quando a regra de uma função é reduzida, o léxico já está no `}` do fim dela. O jeito mais simples é usar as **posições do Bison**: com `%locations` no `.y` e, no `lexer.l`, `%option yylineno` e

```c
#define YY_USER_ACTION yylloc.first_line = yylloc.last_line = yylineno;
```

cada símbolo da regra ganha a sua linha em `@1`, `@2`... (por exemplo, a linha do `ID` de uma declaração é `@2.first_line`).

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

Exemplo de duas ações no `.y`:

```
var_declaration : type_specifier ID ';'
                    { $$ = novo_no_declaracao(TipoDeclaracao::Variavel, @2.first_line);
                      $$->nome = $2; $$->tipo_declarado = $1; }
                ;
program         : declaration_list   { raiz_da_arvore = $1; }
                ;
```

Para conferir: o executável `compilador` com `--arvore` mostra a árvore anotada. Ela deve ficar igual à das árvores montadas à mão (`semantico/arvores_semantico.cpp`, `gerador/arvores_gerador.cpp`) para os mesmos `.cm`, e os alvos `testes_semantico`, `testes_gerador` e `testes_compilador` devem continuar passando.

## 5. Erros léxicos e sintáticos

Todas as etapas usam o mesmo módulo de erros, [`semantico/erros.h`](../semantico/erros.h), para as mensagens terem o mesmo formato e entrarem no resumo do fim:

```cpp
void reportar_erro(Etapa etapa, int linha, const std::string& mensagem,
                   const std::string& trecho = "", int coluna = 0);
```

- **Léxico**, num caractere que não pertence ao C-:
  `reportar_erro(Etapa::Lexica, yylineno, std::string("caractere inválido '") + yytext + "'", yytext);`
- **Sintático**, no `yyerror`:
  `reportar_erro(Etapa::Sintatica, yylineno, s, yytext);` (com `%define parse.error verbose`, o `s` já diz o que era esperado).
- O `trecho` (aqui o `yytext`) é marcado com `^^^^` embaixo da linha do código. Quem souber a coluna pode passá-la em `coluna` (a partir de 1), e o marcador vai direto para ela.
- Fica assim:

```
[Sintático] linha 6: syntax error, unexpected T_ELSE, expecting ';'
     6 |     if (v == 0) return u else return v;
       |                          ^^^^
```

- O parser não precisa parar no primeiro erro, mas, se houve erro léxico ou sintático, o `compilar()` não roda o semântico (a árvore pode estar incompleta) e nenhum `.asm` é gerado. O resumo mostra a contagem por etapa: `2 erros encontrados (Léxico: 1, Sintático: 1).`

## 6. Situação atual do `with_lexer/`

Hoje o `sintatico.y` monta uma árvore própria (`ASTNode`, em `ast.h`/`ast.c`), escrita em C, sem a linha nos nós e com o operador guardado como o código do token, e é compilado à mão com `gcc`. Para ligar ao compilador há dois caminhos:

1. **Montar o `NoArvore` direto nas ações** (seções 2 a 4), compilando o `.y` como C++. É o caminho mais curto: o `ASTNode` deixa de ser necessário.
2. **Manter o `ASTNode` e converter** para `NoArvore` depois do `yyparse()`, numa função do lado do compilador. Mesmo assim, o `ASTNode` precisaria ganhar a linha, e os códigos de token dos operadores teriam de ser traduzidos para o `Operador`.

A escolha é de quem está fazendo o parser; nos dois casos, a ligação continua sendo só a `obter_arvore`.
