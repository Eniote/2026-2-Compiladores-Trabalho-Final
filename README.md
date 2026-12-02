# 2026-2-Compiladores-Trabalho-Final
Implementação de um compilador para uma linguagem simplicicada

## Enunciado
- [ ] Descrever o Processo de construção do AFD minimizado
  - [ ] Consolidar AFD feito membros do grupo no mesmo relatorio
- [ ] Descrever as decisoes de progeto para a implementação do automato
- [ ] Descrever o processo de construção com o gerador de analizador lexico
  - [ ] Referencias
  - [ ] Dificuldades
- [ ] Montar casos de teste
- [ ] Exportar relatorio para PDF


## Google docs com os AFDs
- [Google Docs 1]()
- [Google Docs 2]()

## Pastas do projeto
- common_files ⇾ Onde ficara os arquivos compartilhados por cada parte do projeto, desde o input até as tabelas usadas pelo compilador
- common_lib ⇾ pode ser usado para colocar bibliotecas compatilhadas pelos outros subprojetos. 
- diagrams ⇾ guarda as imagens e arquivos .dot usados dos diagramas para a primeira parte do projeto
- env_test ⇾ um pequeno programa gerado por IA para confirmar que o anbiente esta configurado corretamente. Se esse programa rodar o resto do projeto em cpp deve rodar
- no_lexer ⇾ a primeira parte do projeto em que separamos um subconjunto da BNF para criar manualmente o AFD minimo e implementa-lo em cpp. Aque esta guardado o programa em cpp e um .md com mais detalhes
- with_lexer ⇾ a segunda parte do projeto onde implementamos o resto da BNF o input e output desse subprojeto deve ficar na root para que possa ser usado pelas etapas seguintes. Tem o léxico (Flex) e o sintático (Bison) usados pelo compilador completo; o readme da pasta explica como são compilados
- semantico ⇾ a terceira parte do projeto: o analisador semântico do C- e o módulo de tratamento de erros. Os detalhes estão no README.md da pasta
- gerador ⇾ a geração de código MIPS (última etapa do compilador) e o simulador MARS, em gerador/ferramentas. Os detalhes estão no README.md da pasta
- compilador ⇾ o compilador completo: o executável que liga as etapas (árvore → semântico → MIPS → execução no MARS) e a interface de erros. Tem também a explicação de como o parser se liga a ele (INTEGRACAO_PARSER.md). Os detalhes estão no README.md da pasta

## Como configurar e executar o projeto

### No windows com o CLion

#### Para configurar
1. Clone o repositorio e abra com o clion
2. na root do projeto aperte com o botao direito no CMakeList.txt e selecione a `Reload CMake Project`
3. teste o ambiente rodando o env_test

#### Para rodar
- edite o arquivo de input localizado em common_files 
- escolha a build do CMake que queseja executar
- pessa para compilar e executar

#### Para rodar o compilador (entrega 3)
- escolha o alvo `compilador` e passe o programa e as opções em *Run → Edit Configurations → Program arguments*, por exemplo `../../semantico/testes/validos/gcd.cm --executar` ou `../../common_files/input.txt` (o caminho é relativo à pasta de build do alvo)
- para rodar os testes, escolha os alvos `testes_sintatico`, `testes_semantico`, `testes_gerador` e `testes_compilador`
- as opções e os exemplos estão no compilador/README.md

### No Linux, pelo terminal

#### Para configurar
1. instale as ferramentas. No Ubuntu 24.04 (ou mais novo):
   ```
   sudo apt install g++ cmake flex bison default-jre
   ```
   - o g++ precisa ser da versão 13 ou mais nova (por causa do `std::format`) e o bison, da 3.6 ou mais nova
   - o Java (`default-jre`) só é necessário para executar o código MIPS no MARS
2. na raiz do repositório, gere e compile o projeto na pasta `build`:
   ```
   cmake -S . -B build
   cmake --build build
   ```

#### Para rodar o compilador (entrega 3)
- ainda na raiz do repositório, passe o programa e as opções, por exemplo:
  ```
  build/compilador/compilador semantico/testes/validos/gcd.cm -o build/gcd.asm --executar
  build/compilador/compilador common_files/input.txt
  ```
- os testes:
  ```
  build/with_lexer/testes_sintatico
  build/semantico/testes_semantico
  build/gerador/testes_gerador
  build/compilador/testes_compilador
  ```
- as opções e os exemplos estão no compilador/README.md


### Dependencias Externas
- [winflexbison](https://github.com/lexxmark/winflexbison/releases/tag/v2.5.25) ⇾ o flex e o bison no Windows (o cmakefile esta configurado para adiciona-los altomaticamente). No Linux, o flex e o bison são os instalados no sistema
- [Java](https://adoptium.net/) (8 ou mais novo) ⇾ para rodar o simulador MARS, que já está no repositório em gerador/ferramentas (só é necessário para executar o código MIPS gerado)
- [graphviz](https://graphviz.org/download/) ⇾ para criar imagens dos diagramas apartir de um arquivo .dot (não é necessaio para rodar o codigo)

## Disclamer de Uso de IA
Qualquer uso de IA durante o projeto sera discriminado aqui.

IA foi usada se e somente se estiver discriminado a baixo, ou seja, 
se algo (como esse read-me) não estiver explicitamente discriminado a baixo,
não teve IA envolvina na criação, e se ouve IA na criação ele sera discriminado a baixo

Nenhum codigo gerado por IA foi usado. IA foi usado majoritariamente para pesquisa e consulda de aspectos tecnicos não relacionados diretametne com a materia

### Configuração Inicial do projeto
O gemini foi usado para criar os arquivos de configuração CMakeList.txt na root e 
e para orientar na configuração inicial do ambiente

- Setup do projeto ⇾ https://share.gemini.google/3U0FFGr8NAUt

### Configuração do Graphviz localmente
O Graphviz é uma ferrametne que usa arquivos .dot e uma linguagem propria para gerar diagramas. Daria pra usar o Graphviz na web mas preferimos deixar tudo no mesmo lugar. Nessa parte a IA foi usada para descobrir a existencia do Graphviz e auxiliar na configuração do ambiente para usa-lo local e automaticamente
- O Chat ⇾ https://share.gemini.google/2fnpySTJOkkF

### Exportação da árvore sintática em .dot (parser_ll1)
Na questão 1 da parte 2 (analisador sintático LL(1)), a funcionalidade opcional de exportar a árvore sintática no formato .dot do Graphviz, para depois gerar uma imagem, foi feita com IA. Isso inclui os arquivos `parser_ll1/exportar_dot.h` e `parser_ll1/exportar_dot.cpp` e a opção `--dot` no `parser_ll1/main.cpp`.

### Testes do analisador semântico (semantico)
Na parte 3 (analisador semântico), os casos de teste foram gerados com IA. Isso inclui o arquivo `semantico/testes.cpp` (executável `testes_semantico`), as árvores montadas à mão desses programas em `semantico/arvores_semantico.cpp` e os programas C- usados por ele em `semantico/testes/validos/` e `semantico/testes/erros/`.

**Os testes foram revisados pelos integrantes do grupo antes de entrarem no repositório.**

### Testes do gerador de código (gerador)
Na parte 3 (geração de código MIPS), os casos de teste e os programas C- usados por eles foram gerados com IA. Isso inclui o arquivo `gerador/testes.cpp` (executável `testes_gerador`), as árvores montadas à mão desses programas em `gerador/arvores_gerador.cpp` e os programas C- em `gerador/testes/`.

**Os testes foram revisados pelos integrantes do grupo antes de entrarem no repositório.**

### Testes do compilador (compilador)
Na parte 3 (compilador completo), os casos de teste de ponta a ponta foram gerados com IA. Isso inclui o arquivo `compilador/testes.cpp` (executável `testes_compilador`), que roda o compilador sobre os programas C- de `semantico/testes/` e `gerador/testes/`, e os programas C- curtos com erros léxicos e sintáticos que ele escreve.

**Os testes foram revisados pelos integrantes do grupo antes de entrarem no repositório.**

### Testes do sintático (with_lexer)
Na parte 3 (ligação do parser ao compilador), o teste que compara a árvore montada pelo parser com as árvores montadas à mão foi gerado com IA. Isso inclui o arquivo `with_lexer/testes.cpp` (executável `testes_sintatico`), que usa os programas C- de `semantico/testes/` e `gerador/testes/`.

**Os testes foram revisados pelos integrantes do grupo antes de entrarem no repositório.**

### Documentação das entregas 1, 2 e 3
A documentação das três entregas (1: analisador léxico, 2: analisador sintático, 3: analisador semântico) foi gerada integralmente com IA. Isso inclui, por exemplo, o `parser_ll1/README.md`, o `semantico/README.md`, o `gerador/README.md`, o `compilador/README.md`, o `compilador/INTEGRACAO_PARSER.md` e o `with_lexer/readme`.

**Toda a documentação foi revisada pelos integrantes do grupo antes de entrar no repositório.**


## Referencias

### Especificação do C Minus
A especificação pode ser encontrada no apendice A do livro Compiler Construction: Principle and practices by Kenneth c. Louden

### Como usar o flex
- [Documentation](https://web.mit.edu/gnu/doc/html/flex_1.html)
- [Part 1: Tutorial on Lex/yacc](https://youtu.be/54bo1qaHAfk)
- [a flex manual](https://westes.github.io/flex/manual/Indices.html#Indices)