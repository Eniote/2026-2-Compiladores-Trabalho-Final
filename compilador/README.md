# Entrega 3 – Compilador do C-

O executável **`compilador`** liga as etapas do compilador simplificado do C- num fluxo só, como o `main.c` do TINY (apêndice B do Louden): lê o programa `.cm` com o léxico e o sintático (`with_lexer/`), roda o [semântico](../semantico/README.md) na árvore, gera o assembly MIPS com o [gerador](../gerador/README.md) e, se pedido, executa o programa no simulador MARS.

**Sumário:** [Onde o compilador entra](#onde-o-compilador-entra) · [Arquivos](#organização-dos-arquivos) · [Como executar](#como-executar) · [Exemplo: gcd](#exemplo-completo-gcd) · [Interface de erros](#interface-de-erros) · [De onde vem a árvore](#de-onde-vem-a-árvore) · [Testes](#testes) · [Uso de IA](#uso-de-ia)

## Onde o compilador entra

```
compilador gcd.cm
   │
   ▼
obter_arvore (origem_da_arvore.h) ── léxico e sintático (with_lexer/): yyparse()
   │                                 erros léxicos e sintáticos ──► erros.h
   ▼
compilar (semântico) ── tabela de símbolos, tipos ──► erros.h
   │
   │ teve erro? ── sim ──► resumo dos erros, código de saída 1, nenhum .asm
   ▼ não
gerar_codigo ──► gcd.asm ("Compilado com sucesso: gcd.asm (100 instruções)")
   │
   ▼ com --executar
MARS ──► saída do programa; erros em tempo de execução ──► erros.h (etapa Execução)
```

Os executáveis `semantico` e `gerador` continuam existindo, como ferramentas de cada etapa (rodam os exemplos de cada pasta). O `compilador` é o compilador completo.

## Organização dos arquivos

| Arquivo | Conteúdo |
|---|---|
| `main.cpp` | O driver: lê a linha de comando e chama as etapas na ordem. |
| `origem_da_arvore.h` / `origem_da_arvore.cpp` | O único lugar que sabe de onde vem a árvore: lê o `.cm` com o parser de `with_lexer/`. |
| `execucao.h` / `execucao.cpp` | Roda o `.asm` no MARS e transforma as mensagens de erro do programa em erros da etapa Execução. |
| `testes.cpp` | Executável `testes_compilador`, com os testes de ponta a ponta. |
| `INTEGRACAO_PARSER.md` | Como o parser monta a árvore e reporta os erros. |

Fora desta pasta, o compilador só acrescentou ao que já existia: o trecho marcado com `^^^^`, as cores e a etapa Execução no `semantico/erros.h`, a opção `mostrar_relatorio` no `compilar()`, a contagem de instruções no `gerar_codigo()` e a leitura linha a linha da saída do MARS no `gerador/mars.h`. No `with_lexer/`, o parser passou a montar a árvore do contrato, a reportar os erros pelo `erros.h` e a ser compilado pelo CMake ([INTEGRACAO_PARSER.md](INTEGRACAO_PARSER.md)).

## Como executar

No CLion, recarregue o CMake e escolha o alvo **`compilador`**. Os argumentos vão em *Run → Edit Configurations → Program arguments*. No Linux, a compilação e a execução são pelo terminal ([instruções no README da raiz](../README.md#no-linux-pelo-terminal)); as opções são as mesmas.

```
compilador <programa.cm> [opções]
  -o saida.asm       onde gravar o assembly (padrão: <programa>.asm na pasta atual)
  --fonte            mostra o código-fonte com as linhas numeradas
  --arvore           mostra a árvore sintática anotada pelo semântico
  --tabela           mostra a tabela de símbolos
  --asm              mostra o assembly gerado
  --executar         roda o programa no MARS (o input() lê do teclado)
  --entrada arquivo  roda o programa no MARS lendo o input() do arquivo
  --cores            mensagens de erro sempre coloridas (ex.: no console do CLion)
  --sem-cores        mensagens de erro sem cores
```

- **Código de saída:** `0` se compilou (e, com `--executar`, o programa terminou bem); `1` se houve erro no programa, em qualquer etapa; `2` se a linha de comando está errada (opção desconhecida, arquivo que não existe).
- **O programa** é o caminho do `.cm`, completo ou relativo à pasta em que o compilador roda. No CLion, essa pasta é a de build do alvo (`cmake-build-debug/compilador`), então os exemplos do repositório ficam em `../../semantico/testes/validos/gcd.cm`, `../../gerador/testes/tabuada.cm`...
- **`--executar` e `--entrada`** precisam do Java (8 ou mais novo); o MARS já está no repositório, em `gerador/ferramentas/`.
- **Fora do CLion** (num terminal), a pasta `bin` do MinGW usado na compilação precisa estar no `PATH`. Se outro MinGW vier antes (por exemplo, o do Git Bash), o executável carrega a biblioteca do C++ errada e fecha sem mensagem.

## Exemplo completo: gcd

O programa é o primeiro do apêndice A (`semantico/testes/validos/gcd.cm`):

```c
/* Um programa para calcular o mdc
   pelo algoritmo de Euclides */

int gcd(int u, int v)
{
    if (v == 0) return u;
    else return gcd(v, u - u / v * v);
    /* u-u/v*v == u mod v */
}

void main(void)
{
    int x; int y;
    x = input(); y = input();
    output(gcd(x, y));
}
```

`compilador gcd.cm --tabela --arvore --entrada entrada.txt`, com `36` e `24` no `entrada.txt`:

```
Compilando gcd.cm

== Tabela de símbolos ==

Escopo global (nível 0)
  Nome   Categoria Tipo          Memória         Declarado    Usado nas linhas
  ------ --------- ------------- --------------- ------------ ----------------
  input  função    int(void)     -               pré-definida 14
  output função    void(int)     -               pré-definida 15
  gcd    função    int(int, int) locais: 0 bytes linha 4      7, 15
  main   função    void(void)    locais: 8 bytes linha 11     -

Escopo gcd (nível 1)
  Nome Categoria Tipo Memória                Declarado Usado nas linhas
  ---- --------- ---- ---------------------- --------- ----------------
  u    parâmetro int  parâmetro +0 (4 bytes) linha 4   6, 7
  v    parâmetro int  parâmetro +4 (4 bytes) linha 4   6, 7

Escopo main (nível 1)
  Nome Categoria Tipo Memória            Declarado Usado nas linhas
  ---- --------- ---- ------------------ --------- ----------------
  x    variável  int  local +0 (4 bytes) linha 13  14, 15
  y    variável  int  local +4 (4 bytes) linha 13  14, 15


== Árvore sintática anotada ==

Declaração de função gcd (retorna int)  (linha 4)  [escopo global]
├── Parâmetro u: int  (linha 4)  [escopo gcd, parâmetro +0]
├── Parâmetro v: int  (linha 4)  [escopo gcd, parâmetro +4]
└── Bloco { }  (linha 5)
    └── If  (linha 6)
        ├── Operação ==  (linha 6)  -> int
        │   ├── Variável v  (linha 6)  -> int  [escopo gcd, parâmetro +4]
        │   └── Constante 0  (linha 6)  -> int
        ├── Return  (linha 6)
        │   └── Variável u  (linha 6)  -> int  [escopo gcd, parâmetro +0]
        └── Return  (linha 7)
            └── Chamada gcd( )  (linha 7)  -> int  [escopo global]
                ├── Variável v  (linha 7)  -> int  [escopo gcd, parâmetro +4]
                └── Operação -  (linha 7)  -> int
                    (...)
Declaração de função main (retorna void)  (linha 11)  [escopo global]
└── Bloco { }  (linha 12)
    ├── Declaração de variável x: int  (linha 13)  [escopo main, local +0]
    ├── Declaração de variável y: int  (linha 13)  [escopo main, local +4]
    (...)
    └── Chamada output( )  (linha 15)  -> void  [função pré-definida]
        └── Chamada gcd( )  (linha 15)  -> int  [escopo global]
            ├── Variável x  (linha 15)  -> int  [escopo main, local +0]
            └── Variável y  (linha 15)  -> int  [escopo main, local +4]

Compilado com sucesso: gcd.asm (100 instruções)

== Execução no MARS ==

12
```

O começo do `gcd.asm` (com `--asm` ele aparece inteiro no terminal; a tradução de cada comando está explicada no [README do gerador](../gerador/README.md#exemplo-completo-gcd)):

```asm
# Programa C- "gcd" compilado para MIPS.
# Para executar, na raiz do repositório:
#   java -jar gerador/ferramentas/Mars4_5.jar nc caminho/para/gcd.asm

        .data

        .text
inicio:
        jal     f_main                  # executa o programa
        li      $v0, 10                 # syscall 10: encerra a execução
        syscall

# ---- função gcd (linha 4) ----
f_gcd:
        # prólogo
        addiu   $sp, $sp, -8            # espaço para $ra e $fp antigo
        sw      $ra, 4($sp)             # salva o endereço de retorno
        sw      $fp, 0($sp)             # salva o $fp de quem chamou
        move    $fp, $sp                # $fp aponta para o quadro desta função

        # linha 6: if (v == 0) return u;
        lw      $t0, 12($fp)            # valor de v
        (...)
```

As "100 instruções" são as linhas de instrução do `.asm`; uma pseudo-instrução do MARS (`li`, `bge`...) conta como uma, mesmo que o MARS a expanda em duas.

## Interface de erros

Todas as etapas mostram os erros pelo mesmo módulo ([`semantico/erros.h`](../semantico/erros.h)), no mesmo formato:

```
[Etapa] linha N: mensagem
     N | a linha do código
       |     ^^^^
```

- **A etapa** (`Léxico`, `Sintático`, `Semântico`, `Geração de código` ou `Execução`) diz em que parte do compilador o problema apareceu.
- **A linha do código** vem embaixo da mensagem, com `^^^^` sob o trecho do erro (o nome não declarado, a chamada errada, o `/` da divisão...). Os nós da árvore guardam a linha, mas não a coluna, então o trecho é procurado na linha como palavra inteira; em vetores e chamadas, junto com o `[` ou o `(`. Se não for encontrado, a linha aparece sem o marcador.
- **Cores:** a etapa e o `^^^^` em vermelho e a mensagem em negrito, quando os erros vão para um terminal. No Windows, o console é ativado para aceitar as cores. `--sem-cores` (ou a variável de ambiente `NO_COLOR`) desliga; `--cores` força, para consoles que não se identificam como terminal, como o do CLion.
- **Resumo:** no fim, a contagem por etapa e o que deixou de ser feito, por exemplo `2 erros encontrados (Semântico: 2).` e `O código MIPS não foi gerado.`
- A análise não para no primeiro erro, e um erro não gera outros em cascata (detalhes no [README do semântico](../semantico/README.md#evitando-erros-em-cascata)).

### Semântico

`compilador gcd_sem_declaracoes.cm` (o `common_files/input.txt` com o `return` corrigido):

```
[Semântico] linha 11: a variável 'x' não foi declarada
    11 |     x = input(); y = input();
       |     ^
[Semântico] linha 11: a variável 'y' não foi declarada
    11 |     x = input(); y = input();
       |                  ^

2 erros encontrados (Semântico: 2).
O código MIPS não foi gerado.
```

Outros exemplos, do `compilador com_erros.cm` (12 erros de tipos diferentes):

```
[Semântico] linha 3: o nome 'total' já foi declarado neste escopo (como variável, na linha 2)
     3 | int total;
       |     ^^^^^
[Semântico] linha 22: a função 'soma' espera 2 argumentos, mas recebeu 1
    22 |     k = soma(v);
       |         ^^^^
[Semântico] linha 25: o operando esquerdo de '+' deve ser int, mas é void (a função 'mostra' não devolve valor)
    25 |     k = mostra(k) + 1;
       |         ^^^^^^
[Semântico] linha 29: 'k' não pode ser chamado, pois não é uma função (foi declarado como variável, na linha 21)
    29 |     k(2);
       |     ^^
```

### Sintático

O parser diz o que era esperado e marca o token encontrado no lugar ([detalhes no INTEGRACAO_PARSER.md](INTEGRACAO_PARSER.md#5-erros-léxicos-e-sintáticos)). `compilador input.txt` (o `common_files/input.txt`, o gcd do enunciado com o `return` errado):

```
[Sintático] linha 6: era esperado ')' antes de ','
     6 |     else return(v, u-u/v*v);
       |                  ^

1 erro encontrado (Sintático: 1).
O código MIPS não foi gerado.
```

O parser para no primeiro erro de sintaxe. Quando muita coisa caberia no lugar, a mensagem diz só que o token não era esperado, ou que o arquivo terminou antes do fim do programa.

### Léxico

Um caractere que não pertence ao C- e um comentário sem o `*/` são erros léxicos. O léxico avisa e continua, então um erro léxico pode vir junto de um sintático:

```
[Léxico] linha 3: caractere inválido '@'
     3 |     x = 2 @ 3;
       |           ^
[Sintático] linha 3: era esperado ';' antes de '3'
     3 |     x = 2 @ 3;
       |             ^

2 erros encontrados (Léxico: 1, Sintático: 1).
O código MIPS não foi gerado.
```

Com erro léxico ou sintático, o semântico não roda, porque a árvore pode estar incompleta.

### Geração de código

`compilador gcd.cm -o pasta_que_nao_existe/gcd.asm`:

```
[Geração de código] não foi possível criar o arquivo de saída 'pasta_que_nao_existe/gcd.asm'

1 erro encontrado (Geração de código: 1).
O código MIPS não foi gravado.
```

### Execução

O programa gerado confere a divisão por zero e o índice dos vetores declarados e, se der errado, para com a linha do C- ([detalhes no README do gerador](../gerador/README.md#em-tempo-de-execução)). Com `--executar`, o compilador reconhece essa mensagem e a mostra como as outras:

```
== Execução no MARS ==

[Execução] linha 4: tentativa de dividir por zero
     4 |     output(100 / x);
       |                ^

1 erro encontrado (Execução: 1).
O programa terminou com erro em tempo de execução.
```

```
== Execução no MARS ==

[Execução] linha 5: acesso a v[4], fora dos limites do vetor (de 0 a 3)
     5 |     v[i] = 10;
       |     ^^

1 erro encontrado (Execução: 1).
O programa terminou com erro em tempo de execução.
```

Rodando o `.asm` direto no MARS, sem o compilador, a mesma mensagem aparece como o programa a escreve: `Erro na linha 4: tentativa de dividir por zero`.

## De onde vem a árvore

A árvore vem de um único lugar, o [`origem_da_arvore.h`](origem_da_arvore.h):

```cpp
NoArvore* obter_arvore(const std::string& caminho_do_fonte);
```

Ela abre o `.cm` e chama o parser de `with_lexer/` (`analisar_sintaticamente`, que roda o `yyparse()`), devolvendo a raiz que ele montou, ou `nullptr` se houve erro de sintaxe. Os erros léxicos e sintáticos já foram para o `erros.h`.

As árvores montadas à mão (`semantico/arvores_semantico.cpp` e `gerador/arvores_gerador.cpp`) continuam nos testes do semântico e do gerador, e o `testes_sintatico` confere que o parser monta exatamente essas árvores a partir dos mesmos `.cm`. Como o parser monta cada nó e reporta os erros está no [INTEGRACAO_PARSER.md](INTEGRACAO_PARSER.md).

## Testes

O alvo **`testes_compilador`** roda o executável `compilador` em cada programa, como um usuário rodaria, e confere o código de saída e trechos da saída (`--saidas` mostra a saída de cada caso):

| Casos | O que confere |
|---|---|
| `gcd`, `ordenacao`, `precedencia`, `tabuada`, `funcoes`, `vetores` | compila (código 0) e a saída no MARS, com entradas fixas |
| `escopos` | compila (código 0) |
| `divisao_por_zero`, `indice_fora_do_vetor` | erro de execução: a mensagem com a linha do C- e o `^^^^`, o resumo e o código 1 |
| os 11 programas de `semantico/testes/erros/` | a quantidade de erros semânticos no resumo, o aviso de que o `.asm` não foi gerado e o código 1 |
| `common_files/input.txt` e 4 programas curtos que o teste escreve (`;` faltando, caractere inválido, erro léxico e sintático na mesma linha, comentário sem `*/`) | a mensagem com a linha e o `^^^^`, o resumo por etapa e o código 1 |
| `-o` numa pasta que não existe | o erro da geração de código e o código 1 |
| sem argumentos, opção desconhecida, arquivo que não existe | a explicação e o código 2 |

As mensagens de cada erro semântico são conferidas uma a uma pelo `testes_semantico`, e a árvore do parser, nó a nó, pelo `testes_sintatico`; aqui o foco é o fluxo do compilador inteiro. Sem o Java, os casos que executam no MARS são pulados.

## Uso de IA

Esta documentação, o [INTEGRACAO_PARSER.md](INTEGRACAO_PARSER.md) e os casos de teste do compilador (`testes.cpp`, com os programas curtos com erros léxicos e sintáticos que ele escreve) foram gerados com IA e **revisados pelos integrantes do grupo**. Os detalhes estão na seção "Disclamer de Uso de IA" do [README principal](../README.md).

## Referências

- Louden, *Compiler Construction: Principles and Practice*: capítulo 6 (análise semântica), capítulo 8 (geração de código) e apêndice B (o `main.c` do TINY, modelo do driver: abrir o fonte, `parse()`, `buildSymtab()`, `typeCheck()` e `codeGen()` só se não houve erro).
- [MARS – MIPS Assembler and Runtime Simulator](https://github.com/dpetersanderson/MARS) (execução pela linha de comando).
