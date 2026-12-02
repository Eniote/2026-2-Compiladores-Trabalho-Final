# Entrega 3 – Analisador semântico do C-

Parte 3 do trabalho (compilador simplificado para o C- do apêndice A do Louden). Esta pasta tem o **analisador semântico** e o **módulo de tratamento de erros**. A geração de código MIPS, que usa a árvore anotada e a tabela de símbolos produzidas aqui, está na pasta [`gerador/`](../gerador/README.md).

**Sumário:** [Decisões](#decisões-tomadas) · [Onde o semântico entra](#onde-o-semântico-entra) · [Arquivos](#organização-dos-arquivos) · [Contrato da árvore](#contrato-da-árvore-sintática) · [Tabela de símbolos](#tabela-de-símbolos) · [Uma passada ou duas?](#uma-passada-ou-duas) · [O que é verificado](#o-que-é-verificado) · [Módulo de erros](#módulo-de-tratamento-de-erros) · [Como executar](#como-executar) · [Testes](#testes) · [Uso de IA](#uso-de-ia)

## Enunciado (parte semântica)

> Na análise semântica, vocês devem escolher quais itens vocês farão o tratamento. Eu espero que sejam feitos, pelo menos, a análise da declaração de variáveis e o controle de tipos. [...] O compilador também deve ter um módulo de tratamento de erros. A interface do erro com usuário também será avaliada.

### Decisões tomadas

| Ponto | Decisão |
|---|---|
| Linguagem | C++, como o resto do projeto. |
| Pasta | `semantico/`, separada do `with_lexer/` para não conflitar com o trabalho no léxico e no parser. |
| Entrada | A raiz da árvore sintática entregue pelo parser, no formato definido em [`arvore.h`](arvore.h) (o "contrato" da árvore). |
| Passadas | **Uma passada só** pela árvore, anotando cada nó com o seu símbolo (a "etiqueta"). Explicação [abaixo](#uma-passada-ou-duas). |
| Tabela de símbolos | Pilha de escopos, cada escopo com a sua tabela hash (Louden, seção 6.3). |
| Erros | Não para no primeiro erro: mostra todos, com a linha e o trecho do código, e um resumo no fim. Com erro, não segue para a geração de código. |
| Itens tratados | Os obrigatórios (declaração de variáveis e controle de tipos) e os extras: escopos, funções pré-definidas, argumentos das chamadas, chamar o que não é função, `return` coerente, função `void` em expressão e `void main(void)` no fim. |
| Testes | As árvores dos programas de teste são montadas à mão ([`montar_arvore.h`](montar_arvore.h)), o que permitiu testar o semântico antes do parser. Os mesmos programas estão em `testes/*.cm`, e o `testes_sintatico` confere que o parser monta essas mesmas árvores. |

---

## Onde o semântico entra

```
programa .cm
   │
   ▼
léxico (lexer.l) ──► sintático (sintatico.y) ──► raiz da árvore (arvore.h)
                                                     │
                                                     ▼
                                        semântico (analisador_semantico.cpp)
                                          ├─ monta a tabela de símbolos
                                          ├─ anota cada nó com tipo e símbolo
                                          └─ reporta os erros (erros.h)
                                                     │
                                       teve erro? ── sim ──► para e mostra o resumo
                                                     │ não
                                                     ▼
                                     geração de código MIPS (próxima etapa)
```

O semântico só recebe a raiz da árvore: ele não lê o arquivo `.cm` nem conhece o Flex e o Bison. Por isso pôde ser feito e testado antes do parser ficar pronto, com árvores montadas à mão.

---

## Organização dos arquivos

| Arquivo | Conteúdo |
|---|---|
| `arvore.h` / `arvore.cpp` | Contrato da árvore: tipos de nó, campos, funções de criação e impressão. |
| `erros.h` / `erros.cpp` | Módulo de tratamento de erros, para todas as etapas do compilador. |
| `tabela_simbolos.h` / `tabela_simbolos.cpp` | Tabela de símbolos com escopos aninhados. |
| `analisador_semantico.h` / `analisador_semantico.cpp` | A passada pela árvore: declarações, escopos e verificação de tipos. |
| `compilador.h` / `compilador.cpp` | Fluxo depois do parse: semântico, relatório e decisão de gerar código. |
| `montar_arvore.h` / `montar_arvore.cpp` | Funções curtas para montar árvores à mão (fazem o papel do parser nos exemplos e testes). |
| `exemplos.h` / `exemplos.cpp` | Programas de exemplo (código-fonte + árvore). |
| `main.cpp` | Executável `semantico`, que roda os exemplos. |
| `arvores_semantico.h` / `arvores_semantico.cpp` | As árvores montadas à mão dos programas de `testes/`, usadas pelos testes (e comparadas com as do parser pelo `testes_sintatico`). |
| `testes.cpp` | Executável `testes_semantico`, com os casos de teste. |
| `testes/validos/*.cm`, `testes/erros/*.cm` | Programas C- dos testes. |

---

## Contrato da árvore sintática

A organização segue o `TreeNode` do compilador TINY (Louden, `globals.h`): cada nó tem até 3 filhos (`filho[0..2]`) e um ponteiro `irmao`. **Listas** (declarações, parâmetros, comandos, argumentos) são encadeadas pelo `irmao`. O parser preenche:

| Nó | Exemplo | Campos |
|---|---|---|
| Declaração `Variavel` | `int x;` | `nome`, `tipo_declarado` |
| Declaração `Vetor` | `int a[10];` | `nome`, `tipo_declarado`, `valor` = 10 |
| Declaração `Funcao` | `int f(...) {...}` | `nome`, `tipo_declarado` (retorno), `filho[0]` = parâmetros (`nullptr` para `void`), `filho[1]` = corpo |
| Declaração `Parametro` | `int x` | `nome`, `tipo_declarado` |
| Declaração `ParametroVetor` | `int a[]` | `nome`, `tipo_declarado` |
| Comando `Composto` | `{ ... }` | `filho[0]` = declarações locais, `filho[1]` = comandos |
| Comando `Se` | `if (c) s1 else s2` | `filho[0]` = c, `filho[1]` = s1, `filho[2]` = s2 ou `nullptr` |
| Comando `Enquanto` | `while (c) s` | `filho[0]` = c, `filho[1]` = s |
| Comando `Retorno` | `return e;` | `filho[0]` = e ou `nullptr` |
| Expressão `Atribuicao` | `v = e` | `filho[0]` = v, `filho[1]` = e |
| Expressão `Operacao` | `e1 + e2` | `operador`, `filho[0]`, `filho[1]` |
| Expressão `Constante` | `5` | `valor` |
| Expressão `Variavel` | `x` | `nome` |
| Expressão `VetorIndexado` | `a[e]` | `nome`, `filho[0]` = e |
| Expressão `Chamada` | `f(e1, e2)` | `nome`, `filho[0]` = argumentos |

- O comando `e;` vira o próprio nó da expressão, dentro da lista de comandos. O comando vazio `;` não gera nó.
- Todo nó precisa da `linha`, que aparece nas mensagens de erro.
- Os campos `tipo` e `simbolo` são preenchidos pelo semântico (anotações).

### Como o parser (`sintatico.y`) usa

- Inclui `arvore.h` (no `%code requires`) e declara `%union { NoArvore *node; ... }`. Os não-terminais que geram nós ficam com `%type <node>`.
- O header usa `std::string`, então o código gerado pelo Bison é compilado como **C++** (`sintatico.tab.cpp`, gerado pelo CMake).
- O léxico entrega o texto do `ID`, o valor do `NUM` e a posição de cada token (`yylloc`), de onde vem a linha de cada nó.
- Listas com `adicionar_irmao`, e a raiz guardada numa variável global do parser (como o `savedTree` do TINY):

```
declaration_list:
    declaration_list declaration { $$ = adicionar_irmao($1, $2); }
    | declaration                { $$ = $1; }
    ;
program:
    declaration_list { raiz_da_arvore = $1; $$ = $1; }
    ;
```

- Depois do `yyparse()`, o executável `compilador` passa a raiz para `compilar(raiz, tabela, opcoes, std::cout)` (`compilador.h`). A ação de cada regra está no [INTEGRACAO_PARSER.md](../compilador/INTEGRACAO_PARSER.md#4-cada-regra-da-gramática-e-o-nó-que-ela-monta).

---

## Tabela de símbolos

Estrutura: **pilha de escopos**, e **cada escopo tem a sua tabela hash** (Louden, seção 6.3.4, "escopos aninhados").

```
topo  -> [ sort > bloco da linha 23 ]  hash { t }
         [ sort                     ]  hash { a, low, high, i, k }
fundo -> [ global                   ]  hash { input, output, x, minloc, sort, main }
```

- **Entrar num bloco** `{ }` empilha um escopo vazio; **sair** desempilha.
- **Declarar** insere só no escopo do topo. Por isso a redeclaração é verificada só no topo: dois `int y;` no mesmo bloco é erro, mas um `y` em `f` e outro em `main` é permitido.
- **Buscar** olha do topo para o fundo e para no primeiro que acha: a declaração mais interna esconde as de fora (no exemplo da ordenação, o `x` local de `minloc` esconde o vetor global `x`).
- Cada hash é um vetor de 211 "baldes", e cada balde é uma lista encadeada (encadeamento separado). O tamanho e a função de hash são os do `symtab.c` do TINY.
- Os escopos desempilhados **não são apagados**: os nós da árvore apontam para os símbolos, e a geração de código ainda vai usar esses ponteiros. Também é isso que permite imprimir a tabela completa no fim.

Cada símbolo guarda o que a geração de código vai precisar:

| Campo | Significado |
|---|---|
| `categoria`, `tipo` | variável/vetor/função; `int`, `int[]` ou, nas funções, o tipo de retorno |
| `nivel`, `nome_do_escopo` | 0 = global, 1 = função (parâmetros e corpo), 2 ou mais = blocos internos |
| `armazenamento` | `Global`, `Parametro` ou `Local`: a base do endereço |
| `deslocamento`, `tamanho` | posição em bytes dentro da sua área e quanto ocupa (int = 4, vetor = 4 × elementos, parâmetro vetor = 4, pois guarda o endereço) |
| `tipos_dos_parametros`, `tamanho_das_locais` | nas funções: a assinatura e o total de bytes das variáveis locais (para montar o quadro de ativação) |

Os blocos internos de uma função não reaproveitam posições: cada local tem a sua, e o total vira o `tamanho_das_locais` da função.

---

## Uma passada ou duas?

O TINY faz **duas passadas**: `buildSymtab` monta a tabela e depois `typeCheck` confere os tipos. Isso funciona lá porque o TINY só tem **um escopo global**: no fim da primeira passada a tabela está completa e vale para o programa inteiro, então a segunda passada só consulta.

No C- os escopos **se fecham**. Depois do `}` de um bloco, os nomes dele somem. Se a tabela fosse montada numa passada e consultada em outra, a segunda não saberia mais quais nomes estavam visíveis em cada ponto: precisaria reabrir e fechar os escopos na mesma ordem, ou depender de ponteiros guardados na primeira passada.

Por isso foi feita **uma passada só**, de cima para baixo:

1. Na **descida**, cada declaração é inserida e cada bloco abre o seu escopo. Isso funciona porque no C- tudo é declarado antes de ser usado (e a função entra na tabela antes do corpo, o que permite a recursão).
2. Cada **uso** de nome é procurado na hora, quando a pilha mostra exatamente o que é visível ali. O nó recebe a **etiqueta** `no->simbolo`, apontando para a declaração certa.
3. Na **subida** de cada expressão, o tipo é calculado a partir dos filhos e anotado em `no->tipo`.

A geração de código usa as etiquetas e não precisa refazer nenhuma busca.

---

## O que é verificado

### Declaração de variáveis (obrigatório)

| Regra | Exemplo com erro | Mensagem |
|---|---|---|
| Uso de nome não declarado | `x = 1;` sem `int x;` | `a variável 'x' não foi declarada` |
| Redeclaração no mesmo escopo | `int a; int a[5];` | `o nome 'a' já foi declarado neste escopo (como variável, na linha 2)` |
| Variável `void` | `void v;` | `a variável 'v' não pode ser do tipo void; variáveis e vetores do C- são sempre int` |
| Parâmetro `void` | `int f(void p)` | `o parâmetro 'p' não pode ser do tipo void (...)` |
| Vetor de tamanho zero | `int z[0];` | `o vetor 'z' deve ter tamanho maior que zero (foi declarado com 0)` |

### Controle de tipos (obrigatório)

| Regra | Exemplo com erro | Mensagem |
|---|---|---|
| Operandos de `+ - * / < <= > >= == !=` são int | `x = v + 1;` (v vetor) | `o operando esquerdo de '+' deve ser int, mas é int[] ('v' é um vetor; use um elemento, como v[i])` |
| Valor atribuído é int | `x = v;` | `o valor atribuído a 'x' deve ser int, mas é int[] (...)` |
| Não se atribui a um vetor inteiro | `v = k + 1;` | `não é possível atribuir ao vetor 'v' inteiro; atribua a um elemento, como v[i] = ...` |
| Só vetor pode ser indexado | `x[1]` (x int) | `'x' não é um vetor e não pode ser indexado (foi declarado como int na linha 5)` |
| Índice é int | `v[v]` | `o índice do vetor 'v' deve ser int, mas é int[] (...)` |
| Condição do `if`/`while` é int | `while (output(x))` | `a condição do while deve ser int, mas é void (a função 'output' não devolve valor)` |
| Função usada sem chamar | `x = f;` | `'f' é uma função e só pode ser usada numa chamada, como f(...)` |

### Extras do apêndice A

| Regra | Exemplo com erro | Mensagem |
|---|---|---|
| Escopo por bloco | `int x;` global, outro em `f` e outro num bloco de `f` | (válido: cada uso aponta para o mais interno) |
| `input` e `output` pré-definidas | `int input(void) {...}` | `o nome 'input' já foi declarado neste escopo (como função pré-definida)` |
| Quantidade de argumentos | `soma(1)` | `a função 'soma' espera 2 argumentos, mas recebeu 1` |
| Tipo dos argumentos | `zera(x)` (pede `int v[]`) | `o 1º argumento de 'zera' deve ser um vetor (int[]), mas é int` |
| Chamar o que não é função | `int x; x(3);` | `'x' não pode ser chamado, pois não é uma função (foi declarado como variável, na linha 5)` |
| `return` com valor em função `void` | `void a(void) { return 1; }` | `a função 'a' é void e não pode retornar um valor; use só "return;"` |
| `return` sem valor em função `int` | `int b(void) { return; }` | `a função 'b' retorna int, então o return precisa de um valor` |
| Valor do `return` é int | `return output(1);` | `o valor retornado pela função 'c' deve ser int, mas é void (...)` |
| Função `void` em expressão | `k = mostra(k) + 1;` | `o operando esquerdo de '+' deve ser int, mas é void (a função 'mostra' não devolve valor)` |
| Programa termina com `void main(void)` | sem `main`; `main` no meio; `int main(int a)` | `o programa não tem a função main (...)`, `a função main deve ser a última declaração (...)`, `(...) mas retorna int`, `(...) sem parâmetros` |

### Evitando erros em cascata

Um erro não deve gerar outros erros que são só consequência dele:

- **Tipo `Erro` interno.** Uma expressão que já teve erro avisado recebe o tipo `Erro`, que é aceito em silêncio pelas verificações de fora. Em `k = y + 2;` com `y` não declarado, sai só o aviso do `y`, e não "operando de '+' inválido" nem "valor atribuído inválido".
- **Declaração com erro entra na tabela** com o tipo `Erro`. Depois de `void v;`, o uso `v = 1;` não gera "não foi declarada".
- **Não declarado é avisado uma vez por função.** Se `y` aparece em várias linhas da mesma função, o aviso sai só na primeira.
- **Operações resultam sempre em int**, mesmo com operando errado (o C- não tem booleano; comparação também dá int).
- **Quantidade errada de argumentos** não compara os tipos, pois não dá para saber qual argumento corresponde a qual parâmetro.

---

## Módulo de tratamento de erros

O [`erros.h`](erros.h) é o mesmo para todas as etapas (léxico, sintático, semântico, geração de código e execução), para as mensagens terem um formato só:

```
[Semântico] linha 25: o operando esquerdo de '+' deve ser int, mas é void (a função 'mostra' não devolve valor)
    25 |     k = mostra(k) + 1;
       |         ^^^^^^
```

- `reportar_erro(etapa, linha, mensagem, trecho)` mostra e guarda o erro. A análise continua.
- Se o código-fonte foi carregado (`carregar_codigo_fonte`), a linha do programa aparece embaixo da mensagem, com `^^^^` sob o `trecho` (o nome envolvido no erro, procurado na linha como palavra inteira). Quem souber a coluna, como o léxico e o sintático, pode passá-la no lugar do trecho.
- Num terminal, a etapa e o `^^^^` saem em vermelho (`definir_cores` liga, desliga ou deixa automático).
- `imprimir_resumo_de_erros` mostra o total por etapa, por exemplo `12 erros encontrados (Semântico: 12).`
- O `compilar()` só deixa seguir para a geração de código se não houve erro em nenhuma etapa. Se o léxico ou o sintático falharam, o semântico nem roda (a árvore pode estar incompleta).

---

## Como executar

No CLion, recarregue o CMake e escolha um dos alvos:

- **`semantico`**: roda o semântico sobre os programas de exemplo.

```
semantico                          executa todos os exemplos
semantico gcd ordenacao            executa só os exemplos citados
semantico --tabela --arvore gcd    mostra também a tabela de símbolos e a árvore anotada
semantico --fonte com_erros        mostra também o código-fonte com as linhas numeradas
semantico --listar                 lista os exemplos
```

Exemplos disponíveis: `gcd` e `ordenacao` (os dois programas do apêndice A, sem erros), `gcd_sem_declaracoes` (o `common_files/input.txt`) e `com_erros` (um erro de cada tipo).

- **`testes_semantico`**: roda os 14 casos de teste (`--mensagens` mostra as mensagens de cada um).

O compilador completo, que roda o semântico e depois gera e executa o código MIPS para um `.cm`, é o executável [`compilador`](../compilador/README.md).

Sobre o `common_files/input.txt`: a linha `return(v, u-u/v*v);` é **erro sintático** (no livro é `return gcd(v, u-u/v*v);`), então ele nunca chegaria ao semântico. No exemplo `gcd_sem_declaracoes` essa linha foi corrigida, e sobram os erros semânticos: `x` e `y` são usados no `main` sem serem declarados.

### Exemplo: `semantico --tabela --arvore gcd`

```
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

(...)
Declaração de função main (retorna void)  (linha 11)  [escopo global]
└── Bloco { }  (linha 12)
    ├── Declaração de variável x: int  (linha 13)  [escopo main, local +0]
    ├── Declaração de variável y: int  (linha 13)  [escopo main, local +4]
    ├── Atribuição =  (linha 14)  -> int
    │   ├── Variável x  (linha 14)  -> int  [escopo main, local +0]
    │   └── Chamada input( )  (linha 14)  -> int  [função pré-definida]
    ├── Atribuição =  (linha 14)  -> int
    │   ├── Variável y  (linha 14)  -> int  [escopo main, local +4]
    │   └── Chamada input( )  (linha 14)  -> int  [função pré-definida]
    └── Chamada output( )  (linha 15)  -> void  [função pré-definida]
        └── Chamada gcd( )  (linha 15)  -> int  [escopo global]
            ├── Variável x  (linha 15)  -> int  [escopo main, local +0]
            └── Variável y  (linha 15)  -> int  [escopo main, local +4]

== Resultado ==

Nenhum erro encontrado.
O programa está correto e pode seguir para a geração de código.
```

Depois de `->` está o tipo calculado; entre colchetes, a etiqueta: o escopo em que o nome foi declarado e a posição de memória.

### Exemplo com erros: `semantico gcd_sem_declaracoes`

```
== Análise semântica ==

[Semântico] linha 11: a variável 'x' não foi declarada
    11 |     x = input(); y = input();
       |     ^
[Semântico] linha 11: a variável 'y' não foi declarada
    11 |     x = input(); y = input();
       |                  ^

== Resultado ==

2 erros encontrados (Semântico: 2).
Como houve erros, o código MIPS não será gerado.
```

`x` e `y` também aparecem na linha 12, mas o aviso de nome não declarado sai uma vez só por função (veja [Evitando erros em cascata](#evitando-erros-em-cascata)). O exemplo `com_erros` mostra 12 erros diferentes de uma vez.

---

## Testes

O `testes_semantico` roda 14 casos. Cada caso junta:

- um programa C- em `testes/validos/` (deve passar sem erro) ou `testes/erros/` (deve gerar erros);
- a árvore que o parser geraria para esse programa, montada à mão com [`montar_arvore.h`](montar_arvore.h);
- os erros esperados, na ordem: a linha e um trecho da mensagem;
- em alguns casos, conferências na árvore anotada: o escopo de cada uso e a posição de memória de cada variável.

O caso passa se os erros encontrados forem exatamente os esperados e as conferências baterem. Com `--mensagens`, as mensagens de cada caso aparecem na tela.

Para adicionar um caso: crie o `.cm` na pasta certa, monte a árvore dele em `arvores_semantico.cpp` (seguindo as que já existem) e liste os erros esperados em `testes.cpp`. O `testes_sintatico` confere que o parser monta essa mesma árvore a partir do `.cm`.

---

## Uso de IA

Esta documentação e os casos de teste (`testes.cpp`, as árvores em `arvores_semantico.cpp` e os programas em `testes/`) foram gerados com IA e **revisados pelos integrantes do grupo**. Como nas outras entregas, toda a documentação foi feita assim. Os detalhes estão na seção "Disclamer de Uso de IA" do [README principal](../README.md).

---

## Referências

- Louden, *Compiler Construction: Principles and Practice*, capítulo 6 (análise semântica: tabela de símbolos, escopos, verificação de tipos) e apêndice A (sintaxe e semântica do C-, programas de exemplo).
- Compilador TINY do mesmo livro (`globals.h`, `symtab.c`, `analyze.c`), usado como modelo de organização.
