# Entrega 3 – Gerador de código MIPS do C-

Última etapa do compilador simplificado para o C- do apêndice A do Louden. O gerador recebe a árvore **já anotada pelo semântico** (cada nome aponta para o seu símbolo, com escopo e posição de memória) e escreve um arquivo `.asm` que roda no simulador **MARS**.

**Sumário:** [Decisões](#decisões-tomadas) · [Onde o gerador entra](#onde-o-gerador-entra) · [Arquivos](#organização-dos-arquivos) · [Layout do programa](#layout-do-programa-mips) · [Registro de ativação](#registro-de-ativação) · [Tradução C- → MIPS](#tradução-c---mips) · [Erros](#erros) · [Como executar](#como-executar) · [Exemplo: gcd](#exemplo-completo-gcd) · [Testes](#testes) · [Uso de IA](#uso-de-ia)

## Enunciado (parte de geração de código)

> A geração de código deve ser feita para MIPS. O código deve ser executado por algum simulador de MIPS. Vocês podem gerar o código em um arquivo .txt para ser carregado e executado em um simulador.

### Decisões tomadas

| Ponto | Decisão |
|---|---|
| Simulador | **MARS 4.5** (`ferramentas/Mars4_5.jar`, versão 4.5.1 publicada pelo autor no GitHub, porque o site oficial saiu do ar). Roda pela linha de comando, o que permite testes automáticos. O jar fica no repositório, com a licença (MIT) em `ferramentas/LICENCA-MARS.txt`, para quem clonar não depender de nenhum link externo. |
| Instruções | Pseudo-instruções do MARS liberadas (`li`, `la`, `move`, `sle`, `seq`, `bge`...): o assembly fica mais curto e mais legível. |
| Saída | Um `.asm` por programa, que é texto puro (vale como o ".txt" do enunciado). Os dos exemplos ficam em `saidas/`, versionados, para abrir direto no MARS. |
| Pasta e executável | `gerador/`, com executável próprio. O `compilar()` fica na `semantico_lib`; se ele chamasse o gerador, as duas bibliotecas dependeriam uma da outra. |
| Registro de ativação | `$fp` aponta para o `$fp` antigo e o `$ra` salvos; parâmetros acima dele, locais abaixo. Os deslocamentos são os que o semântico já calculou ([detalhes](#registro-de-ativação)). |
| Argumentos | Quem chama reserva o espaço e grava os argumentos **da esquerda para a direita**: `f(input(), input())` lê na ordem em que está escrito. |
| Expressões | Temporários na pilha, como o TINY: o resultado fica em `$t0`; numa operação o lado esquerdo espera na pilha. Simples e sempre correto, sem alocação de registradores. |
| Erros em execução | Divisão por zero e índice fora de vetor declarado param o programa com a linha do C- ([detalhes](#erros-em-tempo-de-execução)). |

---

## Onde o gerador entra

```
programa .cm → léxico → sintático → semântico ──► árvore anotada + tabela de símbolos
                                                     │
                                       teve erro? ── sim ──► para (nenhum .asm é gerado)
                                                     │ não
                                                     ▼
                                         gerar_codigo(raiz, caminho)  ──►  programa.asm  ──►  MARS
```

O gerador só precisa da raiz: as etiquetas do semântico (`no->simbolo`) dizem onde cada variável está e quantos bytes de locais cada função usa. Por isso nem o `arvore.h` nem o `Simbolo` precisaram mudar. Esse fluxo completo, `yyparse()` → `compilar()` → `gerar_codigo()` → MARS, está no executável [`compilador`](../compilador/README.md).

---

## Organização dos arquivos

| Arquivo | Conteúdo |
|---|---|
| `gerador_mips.h` / `gerador_mips.cpp` | `gerar_codigo()`: percorre a árvore anotada e escreve o assembly. |
| `mars.h` / `mars.cpp` | Executa um `.asm` no MARS pela linha de comando (usado pelo `--executar`, pelos testes e pelo `compilador`, que lê a saída linha a linha). |
| `main.cpp` | Executável `gerador`: compila os exemplos do semântico e grava `saidas/<exemplo>.asm`. |
| `testes.cpp`, `testes/*.cm` | Executável `testes_gerador`: gera e roda cada programa no MARS, comparando a saída. |
| `arvores_gerador.h` / `arvores_gerador.cpp` | As árvores montadas à mão dos programas de `testes/`, usadas pelos testes (e comparadas com as do parser pelo `testes_sintatico`). |
| `saidas/*.asm` | Assembly gerado para os exemplos `gcd` e `ordenacao`. |
| `ferramentas/` | O simulador MARS e a licença dele. |

No `semantico/` só entrou uma função: `linha_do_codigo_fonte()` no `erros.h`, usada nos comentários do `.asm`.

---

## Layout do programa MIPS

```asm
        .data
g_x: .space 40                          # vetores e variáveis globais, com zero
        .text
inicio:
        jal     f_main                  # o MARS começa pela primeira instrução do .text
        li      $v0, 10                 # syscall 10: encerra
        syscall
f_gcd:  ...                             # uma função depois da outra
f_main: ...
        .data / .text                   # no fim, só se usadas: mensagens e rotinas de erro
```

| Rótulo | Uso |
|---|---|
| `g_<nome>` | variável ou vetor global (o prefixo evita colisão com mnemônicos: uma variável `b` ou `add`) |
| `f_<nome>` / `f_<nome>_fim` | início da função / epílogo (destino do `return`) |
| `L_senao_N`, `L_fim_se_N` | `if`/`else` número N |
| `L_enquanto_N`, `L_fim_enquanto_N` | `while` número N |
| `erro_divisao_por_zero`, `erro_indice_fora_do_vetor`, `encerrar_com_erro` | rotinas de erro em tempo de execução |

Para a apresentação, o `.asm` traz um cabeçalho com o nome do programa e o comando para rodar, o comentário `# linha N: <código C->` antes do código de cada linha e o prólogo e o epílogo comentados.

---

## Registro de ativação

Louden, seções 7.2 e 7.3 (ambiente baseado em pilha). A pilha cresce para endereços menores.

```
quem chama:   addiu $sp, $sp, -4n                reserva os n argumentos
              (calcula o arg i em $t0; sw $t0, 4i($sp))   da esquerda para a direita
              jal   f_nome
              addiu $sp, $sp, 4n                 descarta os argumentos
              move  $t0, $v0                     valor devolvido
prólogo:      addiu $sp, $sp, -8
              sw    $ra, 4($sp)
              sw    $fp, 0($sp)
              move  $fp, $sp
              addiu $sp, $sp, -tamanho_das_locais
epílogo:      move  $sp, $fp
              lw    $fp, 0($sp)
              lw    $ra, 4($sp)
              addiu $sp, $sp, 8
              jr    $ra
```

**Como o deslocamento do semântico vira endereço:**

| Armazenamento | Endereço | Por quê |
|---|---|---|
| `Global` | rótulo `g_<nome>` | a área global é o `.data` |
| `Parametro` | `$fp + 8 + deslocamento` | os 8 bytes são o `$fp` antigo e o `$ra`; o 1º argumento é o que fica mais perto deles |
| `Local` | `$fp − (deslocamento + tamanho)` | as locais ficam logo abaixo do `$fp`; somar o tamanho faz o elemento 0 de um vetor ficar no endereço mais baixo, e o índice cresce para cima |

Quadro de `gcd(36, 24)` chamada pelo `main`, a partir do `$sp` inicial do MARS (`0x7FFFEFFC`). Os endereços foram conferidos no MARS:

```
endereço     conteúdo                          relativo ao $fp de gcd
0x7FFFEFF8   $ra do main                       ┐
0x7FFFEFF4   $fp antigo                        │ quadro do main
0x7FFFEFF0   x = 36  (local, desloc. 0)        │ $fp_main − 4
0x7FFFEFEC   y = 24  (local, desloc. 4)        ┘ $fp_main − 8
0x7FFFEFE8   v = 24  (2º argumento, desloc. 4)   $fp + 12  ┐
0x7FFFEFE4   u = 36  (1º argumento, desloc. 0)   $fp + 8   │ quadro do gcd
0x7FFFEFE0   $ra (volta para o main)             $fp + 4   │
0x7FFFEFDC   $fp do main                         $fp + 0   ┘ ← $fp e $sp (gcd não tem locais)
```

Cada chamada recursiva fica 16 bytes abaixo da anterior (8 dos argumentos + 8 do `$fp` e do `$ra`): `gcd(24, 12)` tem `$fp = 0x7FFFEFCC` e `gcd(12, 0)` tem `$fp = 0x7FFFEFBC`.

Os blocos internos não abrem quadro novo: as locais de todos os blocos de uma função já estão contadas no `tamanho_das_locais`, cada uma com a sua posição.

---

## Tradução C- → MIPS

| C- | MIPS gerado |
|---|---|
| `5` | `li $t0, 5` |
| `x` (int) | `lw $t0, g_x` / `lw $t0, 8($fp)` / `lw $t0, -4($fp)` |
| `v` (vetor inteiro, como argumento) | o endereço: `la $t0, g_v` / `addiu $t0, $fp, -20` / `lw $t0, 8($fp)` (parâmetro vetor já guarda o endereço) |
| `v[i]` | `i` em `$t0`; `sll $t0, $t0, 2`; base em `$t1`; `add $t0, $t1, $t0`; `lw $t0, 0($t0)` |
| `e1 + e2` (`-`, `*`) | `e1`; empilha; `e2`; desempilha em `$t1`; `add $t0, $t1, $t0` (`sub`, `mul`) |
| `e1 / e2` | igual, com teste do divisor; `div $t1, $t0`; `mflo $t0` |
| `<  <=  >  >=  ==  !=` | `slt`, `sle`, `sgt`, `sge`, `seq`, `sne`: deixam 1 ou 0 (o C- não tem booleano) |
| `x = e` | `e`; `sw $t0, <endereço de x>` (o valor fica em `$t0`: `a = b = 3` funciona) |
| `v[i] = e` | endereço de `v[i]`; empilha; `e`; desempilha em `$t1`; `sw $t0, 0($t1)` |
| `if (c) s1 else s2` | `c`; `beq $t0, $zero, L_senao_N`; `s1`; `j L_fim_se_N`; `L_senao_N:` `s2`; `L_fim_se_N:` |
| `while (c) s` | `L_enquanto_N:` `c`; `beq $t0, $zero, L_fim_enquanto_N`; `s`; `j L_enquanto_N`; `L_fim_enquanto_N:` |
| `return e;` | `e`; `move $v0, $t0`; `j f_<função>_fim` |
| `f(a, b)` | [sequência de chamada](#registro-de-ativação) |
| `input()` | `li $v0, 5`; `syscall`; `move $t0, $v0` |
| `output(e)` | `e`; `move $a0, $t0`; `li $v0, 1`; `syscall`; depois `'\n'` com a syscall 11 |

**Por que temporários na pilha:** em `a - b * c`, o valor de `a` precisa esperar enquanto `b * c` é calculado, e `b * c` pode ter chamadas de função que usam os mesmos registradores. Guardando `a` na pilha, nenhum registrador precisa sobreviver a uma chamada, e o mesmo esquema serve para qualquer profundidade de expressão.

---

## Erros

### Na geração

O gerador usa o mesmo módulo de erros das outras etapas (`erros.h`, `Etapa::GeracaoCodigo`):

```
[Geração de código] não foi possível criar o arquivo de saída 'C:/.../x.asm'
```

O gerador só roda se o `compilar()` não encontrou erros. Um programa com erro semântico não gera `.asm`.

### Em tempo de execução

O programa gerado testa, antes de executar:

| Erro | Mensagem (exemplo) |
|---|---|
| divisão por zero | `Erro na linha 4: tentativa de dividir por zero` |
| índice fora de um vetor declarado | `Erro na linha 5: acesso a v[4], fora dos limites do vetor (de 0 a 3)` |

A mensagem diz a linha do C-, e o programa termina com **código de saída 1** (syscall 17), o que permite aos testes diferenciar "terminou bem" de "parou com erro".

Rodando pelo `compilador --executar`, essa mensagem é reconhecida e mostrada no formato dos erros de compilação, com a etapa, a linha do código e o `^^^^`:

```
[Execução] linha 4: tentativa de dividir por zero
     4 |     output(100 / x);
       |                ^
```

- **Por que testar a divisão:** no MIPS, `div` por zero não para o programa, e o resultado fica indefinido.
- **Parâmetro vetor não é conferido:** `int a[]` recebe só o endereço, sem o tamanho, então não há com o que comparar o índice.
- **Mensagens sem acento:** o MARS grava cada caractere de um `.asciiz` como um byte e imprime byte a byte, então `ç` e `ã` saem trocados no terminal. As frases foram escolhidas para não precisar de acento.

---

## Como executar

### Gerar o assembly

No CLion, recarregue o CMake e escolha o alvo **`gerador`**:

```
gerador                          compila todos os exemplos e grava saidas/<exemplo>.asm
gerador gcd                      só o exemplo citado
gerador --asm gcd                mostra também o assembly no terminal
gerador --executar gcd           roda o .asm no MARS logo depois de gerar (lê do teclado)
gerador --tabela --arvore gcd    mostra também a tabela de símbolos e a árvore anotada
gerador --listar                 lista os exemplos
```

Os exemplos `gcd_sem_declaracoes` e `com_erros` param no semântico, de propósito, e não geram `.asm`.

Para compilar um `.cm` qualquer (e não só os exemplos), use o executável [`compilador`](../compilador/README.md).

### No MARS (interface gráfica)

Requer Java (8 ou mais novo).

1. Abra `gerador/ferramentas/Mars4_5.jar` (dois cliques, ou `java -jar gerador/ferramentas/Mars4_5.jar`).
2. *File → Open* e escolha, por exemplo, `gerador/saidas/gcd.asm`.
3. *Run → Assemble* (F3) e depois *Run → Go* (F5).
4. Digite os números pedidos pelo `input()` no painel *Run I/O*, embaixo.

### No MARS (linha de comando)

Na raiz do repositório:

```
java -jar gerador/ferramentas/Mars4_5.jar nc gerador/saidas/gcd.asm
```

O `nc` tira o aviso de copyright, para a saída ser só a do programa. A entrada pode vir de um arquivo: `... nc gerador/saidas/gcd.asm < entrada.txt`.

---

## Exemplo completo: gcd

Programa do apêndice A (como está em `semantico/exemplos.cpp`):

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

Trecho de `saidas/gcd.asm` (o arquivo completo também tem a rotina da divisão por zero):

```asm
# ---- função gcd (linha 4) ----
f_gcd:
        # prólogo
        addiu   $sp, $sp, -8            # espaço para $ra e $fp antigo
        sw      $ra, 4($sp)             # salva o endereço de retorno
        sw      $fp, 0($sp)             # salva o $fp de quem chamou
        move    $fp, $sp                # $fp aponta para o quadro desta função

        # linha 6: if (v == 0) return u;
        lw      $t0, 12($fp)            # valor de v
        addiu   $sp, $sp, -4
        sw      $t0, 0($sp)             # empilha o operando esquerdo de ==
        li      $t0, 0                  # constante
        lw      $t1, 0($sp)             # desempilha o operando esquerdo de ==
        addiu   $sp, $sp, 4
        seq     $t0, $t1, $t0           # ==
        beq     $t0, $zero, L_senao_1   # condição falsa: pula o então
        lw      $t0, 8($fp)             # valor de u
        move    $v0, $t0                # valor de retorno
        j       f_gcd_fim               # sai da função
        j       L_fim_se_1              # fim do então: pula o senão
L_senao_1:

        # linha 7: else return gcd(v, u - u / v * v);
        addiu   $sp, $sp, -8            # espaço para os argumentos de gcd
        lw      $t0, 12($fp)            # valor de v
        sw      $t0, 0($sp)             # 1º argumento
        (... u - u / v * v com temporários na pilha ...)
        sw      $t0, 4($sp)             # 2º argumento
        jal     f_gcd                   # chama gcd
        addiu   $sp, $sp, 8             # descarta os argumentos
        move    $t0, $v0                # valor devolvido por gcd
        move    $v0, $t0                # valor de retorno
        j       f_gcd_fim               # sai da função
L_fim_se_1:

f_gcd_fim:
        # epílogo
        move    $sp, $fp                # descarta as locais
        lw      $fp, 0($sp)             # restaura o $fp de quem chamou
        lw      $ra, 4($sp)             # restaura o endereço de retorno
        addiu   $sp, $sp, 8             # libera $ra e $fp antigo
        jr      $ra                     # volta para quem chamou
```

Execução no MARS, com 36 e 24 digitados:

```
> java -jar gerador/ferramentas/Mars4_5.jar nc gerador/saidas/gcd.asm
36
24
12
```

O `j L_fim_se_1` logo depois do `j f_gcd_fim` nunca executa: o gerador traduz cada comando do mesmo jeito, sem otimizar. Da mesma forma, `move $t0, $v0` seguido de `move $v0, $t0` vem de duas regras independentes (o valor da chamada vai para `$t0`; o `return` move `$t0` para `$v0`).

---

## Testes

O alvo **`testes_gerador`** gera o `.asm` de cada programa, roda no MARS com entradas fixas e compara a saída e o código de saída com os esperados (`--saidas` mostra cada execução):

| Caso | O que exercita | Entrada → saída |
|---|---|---|
| `gcd` (apêndice A) | recursão, divisão | `36 24` → `12`; `17 5` → `1`; `100 75` → `25` |
| `ordenacao` (apêndice A) | vetor global, vetor como parâmetro, `while` | 10 números → os mesmos, ordenados (com negativos e repetidos) |
| `testes/precedencia.cm` | precedência, associatividade, comparações, `x = y = e` | `5` → `14 20 3 6 3 -5 1 0 1 0 1 0 20` |
| `testes/tabuada.cm` | `while` aninhado, `if`/`else`, bloco com declaração | `3` → tabuada 3×3, `1`, `300` |
| `testes/funcoes.cm` | recursão (fatorial), ordem dos argumentos, função `void`, chamada dentro de expressão | `5 9 4` → `120 5 5` |
| `testes/vetores.cm` | vetor local, passagem por referência, alteração pelo parâmetro | `1 2 3 4 5` → `2 4 6 8 10 30 60` |
| `testes/divisao_por_zero.cm` | erro em execução | `0` → mensagem e código 1 |
| `testes/indice_fora_do_vetor.cm` | erro em execução, vetor local e global, índice negativo | `4` → mensagem e código 1 |
| erro ao gravar | módulo de erros, `Etapa::GeracaoCodigo` | caminho inválido → `[Geração de código] ...` |

Assim como no semântico, as árvores dos programas são montadas à mão (`montar_arvore.h`), e o `testes_sintatico` confere que o parser monta as mesmas a partir dos `.cm`. Se o Java não estiver instalado, os testes avisam e conferem só a geração dos `.asm`.

---

## Uso de IA

Esta documentação, os casos de teste (`testes.cpp` e as árvores em `arvores_gerador.cpp`) e os programas C- usados por eles (`testes/*.cm`) foram gerados com IA e **revisados pelos integrantes do grupo**. Os detalhes estão na seção "Disclamer de Uso de IA" do [README principal](../README.md).

---

## Referências

- Louden, *Compiler Construction: Principles and Practice*, capítulo 7 (ambientes de execução: pilha, registros de ativação, `fp`/`sp`, passagem de parâmetros, vetores por referência) e capítulo 8 (geração de código por percurso da árvore, temporários na pilha; o `cgen.c` do TINY como modelo).
- Patterson e Hennessy, *Computer Organization and Design*, apêndice A (assemblers, linkers e o simulador SPIM: convenções de registradores e chamadas de sistema).
- [MARS – MIPS Assembler and Runtime Simulator](https://github.com/dpetersanderson/MARS) (chamadas de sistema e pseudo-instruções aceitas).
