# Programa C- "ordenacao" compilado para MIPS.
# Para executar, na raiz do repositório:
#   java -jar gerador/ferramentas/Mars4_5.jar nc gerador/saidas/ordenacao.asm

        .data
g_x: .space 40                          # int x[10] (linha 3)

        .text
inicio:
        jal     f_main                  # executa o programa
        li      $v0, 10                 # syscall 10: encerra a execução
        syscall

# ---- função minloc (linha 5) ----
f_minloc:
        # prólogo
        addiu   $sp, $sp, -8            # espaço para $ra e $fp antigo
        sw      $ra, 4($sp)             # salva o endereço de retorno
        sw      $fp, 0($sp)             # salva o $fp de quem chamou
        move    $fp, $sp                # $fp aponta para o quadro desta função
        addiu   $sp, $sp, -12           # reserva 12 bytes para as locais

        # linha 7: k = low;
        lw      $t0, 12($fp)            # valor de low
        sw      $t0, -12($fp)           # k = $t0

        # linha 8: x = a[low];
        lw      $t0, 12($fp)            # valor de low
        sll     $t0, $t0, 2             # índice * 4 (cada int tem 4 bytes)
        lw      $t1, 8($fp)             # endereço guardado em a
        add     $t0, $t1, $t0           # endereço de a[índice]
        lw      $t0, 0($t0)             # valor de a[índice]
        sw      $t0, -8($fp)            # x = $t0

        # linha 9: i = low + 1;
        lw      $t0, 12($fp)            # valor de low
        addiu   $sp, $sp, -4
        sw      $t0, 0($sp)             # empilha o operando esquerdo de +
        li      $t0, 1                  # constante
        lw      $t1, 0($sp)             # desempilha o operando esquerdo de +
        addiu   $sp, $sp, 4
        add     $t0, $t1, $t0           # +
        sw      $t0, -4($fp)            # i = $t0

        # linha 10: while (i < high)
L_enquanto_1:
        lw      $t0, -4($fp)            # valor de i
        addiu   $sp, $sp, -4
        sw      $t0, 0($sp)             # empilha o operando esquerdo de <
        lw      $t0, 16($fp)            # valor de high
        lw      $t1, 0($sp)             # desempilha o operando esquerdo de <
        addiu   $sp, $sp, 4
        slt     $t0, $t1, $t0           # <
        beq     $t0, $zero, L_fim_enquanto_1 # condição falsa: sai do laço

        # linha 11: {   if (a[i] < x)
        lw      $t0, -4($fp)            # valor de i
        sll     $t0, $t0, 2             # índice * 4 (cada int tem 4 bytes)
        lw      $t1, 8($fp)             # endereço guardado em a
        add     $t0, $t1, $t0           # endereço de a[índice]
        lw      $t0, 0($t0)             # valor de a[índice]
        addiu   $sp, $sp, -4
        sw      $t0, 0($sp)             # empilha o operando esquerdo de <
        lw      $t0, -8($fp)            # valor de x
        lw      $t1, 0($sp)             # desempilha o operando esquerdo de <
        addiu   $sp, $sp, 4
        slt     $t0, $t1, $t0           # <
        beq     $t0, $zero, L_fim_se_2  # condição falsa: pula o então

        # linha 12: {   x = a[i];
        lw      $t0, -4($fp)            # valor de i
        sll     $t0, $t0, 2             # índice * 4 (cada int tem 4 bytes)
        lw      $t1, 8($fp)             # endereço guardado em a
        add     $t0, $t1, $t0           # endereço de a[índice]
        lw      $t0, 0($t0)             # valor de a[índice]
        sw      $t0, -8($fp)            # x = $t0

        # linha 13: k = i; }
        lw      $t0, -4($fp)            # valor de i
        sw      $t0, -12($fp)           # k = $t0
L_fim_se_2:

        # linha 14: i = i + 1;
        lw      $t0, -4($fp)            # valor de i
        addiu   $sp, $sp, -4
        sw      $t0, 0($sp)             # empilha o operando esquerdo de +
        li      $t0, 1                  # constante
        lw      $t1, 0($sp)             # desempilha o operando esquerdo de +
        addiu   $sp, $sp, 4
        add     $t0, $t1, $t0           # +
        sw      $t0, -4($fp)            # i = $t0
        j       L_enquanto_1            # volta para testar a condição
L_fim_enquanto_1:

        # linha 16: return k;
        lw      $t0, -12($fp)           # valor de k
        move    $v0, $t0                # valor de retorno
        j       f_minloc_fim            # sai da função

f_minloc_fim:
        # epílogo
        move    $sp, $fp                # descarta as locais
        lw      $fp, 0($sp)             # restaura o $fp de quem chamou
        lw      $ra, 4($sp)             # restaura o endereço de retorno
        addiu   $sp, $sp, 8             # libera $ra e $fp antigo
        jr      $ra                     # volta para quem chamou

# ---- função sort (linha 19) ----
f_sort:
        # prólogo
        addiu   $sp, $sp, -8            # espaço para $ra e $fp antigo
        sw      $ra, 4($sp)             # salva o endereço de retorno
        sw      $fp, 0($sp)             # salva o $fp de quem chamou
        move    $fp, $sp                # $fp aponta para o quadro desta função
        addiu   $sp, $sp, -12           # reserva 12 bytes para as locais

        # linha 21: i = low;
        lw      $t0, 12($fp)            # valor de low
        sw      $t0, -4($fp)            # i = $t0

        # linha 22: while (i < high - 1)
L_enquanto_3:
        lw      $t0, -4($fp)            # valor de i
        addiu   $sp, $sp, -4
        sw      $t0, 0($sp)             # empilha o operando esquerdo de <
        lw      $t0, 16($fp)            # valor de high
        addiu   $sp, $sp, -4
        sw      $t0, 0($sp)             # empilha o operando esquerdo de -
        li      $t0, 1                  # constante
        lw      $t1, 0($sp)             # desempilha o operando esquerdo de -
        addiu   $sp, $sp, 4
        sub     $t0, $t1, $t0           # -
        lw      $t1, 0($sp)             # desempilha o operando esquerdo de <
        addiu   $sp, $sp, 4
        slt     $t0, $t1, $t0           # <
        beq     $t0, $zero, L_fim_enquanto_3 # condição falsa: sai do laço

        # linha 24: k = minloc(a, i, high);
        addiu   $sp, $sp, -12           # espaço para os argumentos de minloc
        lw      $t0, 8($fp)             # endereço guardado em a
        sw      $t0, 0($sp)             # 1º argumento
        lw      $t0, -4($fp)            # valor de i
        sw      $t0, 4($sp)             # 2º argumento
        lw      $t0, 16($fp)            # valor de high
        sw      $t0, 8($sp)             # 3º argumento
        jal     f_minloc                # chama minloc
        addiu   $sp, $sp, 12            # descarta os argumentos
        move    $t0, $v0                # valor devolvido por minloc
        sw      $t0, -8($fp)            # k = $t0

        # linha 25: t = a[k];
        lw      $t0, -8($fp)            # valor de k
        sll     $t0, $t0, 2             # índice * 4 (cada int tem 4 bytes)
        lw      $t1, 8($fp)             # endereço guardado em a
        add     $t0, $t1, $t0           # endereço de a[índice]
        lw      $t0, 0($t0)             # valor de a[índice]
        sw      $t0, -12($fp)           # t = $t0

        # linha 26: a[k] = a[i];
        lw      $t0, -8($fp)            # valor de k
        sll     $t0, $t0, 2             # índice * 4 (cada int tem 4 bytes)
        lw      $t1, 8($fp)             # endereço guardado em a
        add     $t0, $t1, $t0           # endereço de a[índice]
        addiu   $sp, $sp, -4
        sw      $t0, 0($sp)             # empilha o endereço de a[...]
        lw      $t0, -4($fp)            # valor de i
        sll     $t0, $t0, 2             # índice * 4 (cada int tem 4 bytes)
        lw      $t1, 8($fp)             # endereço guardado em a
        add     $t0, $t1, $t0           # endereço de a[índice]
        lw      $t0, 0($t0)             # valor de a[índice]
        lw      $t1, 0($sp)             # desempilha o endereço de a[...]
        addiu   $sp, $sp, 4
        sw      $t0, 0($t1)             # a[...] = $t0

        # linha 27: a[i] = t;
        lw      $t0, -4($fp)            # valor de i
        sll     $t0, $t0, 2             # índice * 4 (cada int tem 4 bytes)
        lw      $t1, 8($fp)             # endereço guardado em a
        add     $t0, $t1, $t0           # endereço de a[índice]
        addiu   $sp, $sp, -4
        sw      $t0, 0($sp)             # empilha o endereço de a[...]
        lw      $t0, -12($fp)           # valor de t
        lw      $t1, 0($sp)             # desempilha o endereço de a[...]
        addiu   $sp, $sp, 4
        sw      $t0, 0($t1)             # a[...] = $t0

        # linha 28: i = i + 1;
        lw      $t0, -4($fp)            # valor de i
        addiu   $sp, $sp, -4
        sw      $t0, 0($sp)             # empilha o operando esquerdo de +
        li      $t0, 1                  # constante
        lw      $t1, 0($sp)             # desempilha o operando esquerdo de +
        addiu   $sp, $sp, 4
        add     $t0, $t1, $t0           # +
        sw      $t0, -4($fp)            # i = $t0
        j       L_enquanto_3            # volta para testar a condição
L_fim_enquanto_3:

f_sort_fim:
        # epílogo
        move    $sp, $fp                # descarta as locais
        lw      $fp, 0($sp)             # restaura o $fp de quem chamou
        lw      $ra, 4($sp)             # restaura o endereço de retorno
        addiu   $sp, $sp, 8             # libera $ra e $fp antigo
        jr      $ra                     # volta para quem chamou

# ---- função main (linha 32) ----
f_main:
        # prólogo
        addiu   $sp, $sp, -8            # espaço para $ra e $fp antigo
        sw      $ra, 4($sp)             # salva o endereço de retorno
        sw      $fp, 0($sp)             # salva o $fp de quem chamou
        move    $fp, $sp                # $fp aponta para o quadro desta função
        addiu   $sp, $sp, -4            # reserva 4 bytes para as locais

        # linha 34: i = 0;
        li      $t0, 0                  # constante
        sw      $t0, -4($fp)            # i = $t0

        # linha 35: while (i < 10)
L_enquanto_4:
        lw      $t0, -4($fp)            # valor de i
        addiu   $sp, $sp, -4
        sw      $t0, 0($sp)             # empilha o operando esquerdo de <
        li      $t0, 10                 # constante
        lw      $t1, 0($sp)             # desempilha o operando esquerdo de <
        addiu   $sp, $sp, 4
        slt     $t0, $t1, $t0           # <
        beq     $t0, $zero, L_fim_enquanto_4 # condição falsa: sai do laço

        # linha 36: {   x[i] = input();
        lw      $t0, -4($fp)            # valor de i
        li      $a1, 36                 # linha do C-, para a mensagem de erro
        li      $a2, 10                 # elementos de x
        la      $a3, nome_x             # nome do vetor, para a mensagem de erro
        bltz    $t0, erro_indice_fora_do_vetor # índice < 0
        bge     $t0, $a2, erro_indice_fora_do_vetor # índice >= elementos
        sll     $t0, $t0, 2             # índice * 4 (cada int tem 4 bytes)
        la      $t1, g_x                # endereço de x
        add     $t0, $t1, $t0           # endereço de x[índice]
        addiu   $sp, $sp, -4
        sw      $t0, 0($sp)             # empilha o endereço de x[...]
        li      $v0, 5                  # syscall 5: lê um inteiro
        syscall
        move    $t0, $v0                # valor lido
        lw      $t1, 0($sp)             # desempilha o endereço de x[...]
        addiu   $sp, $sp, 4
        sw      $t0, 0($t1)             # x[...] = $t0

        # linha 37: i = i + 1; }
        lw      $t0, -4($fp)            # valor de i
        addiu   $sp, $sp, -4
        sw      $t0, 0($sp)             # empilha o operando esquerdo de +
        li      $t0, 1                  # constante
        lw      $t1, 0($sp)             # desempilha o operando esquerdo de +
        addiu   $sp, $sp, 4
        add     $t0, $t1, $t0           # +
        sw      $t0, -4($fp)            # i = $t0
        j       L_enquanto_4            # volta para testar a condição
L_fim_enquanto_4:

        # linha 38: sort(x, 0, 10);
        addiu   $sp, $sp, -12           # espaço para os argumentos de sort
        la      $t0, g_x                # endereço de x
        sw      $t0, 0($sp)             # 1º argumento
        li      $t0, 0                  # constante
        sw      $t0, 4($sp)             # 2º argumento
        li      $t0, 10                 # constante
        sw      $t0, 8($sp)             # 3º argumento
        jal     f_sort                  # chama sort
        addiu   $sp, $sp, 12            # descarta os argumentos
        move    $t0, $v0                # valor devolvido por sort

        # linha 39: i = 0;
        li      $t0, 0                  # constante
        sw      $t0, -4($fp)            # i = $t0

        # linha 40: while (i < 10)
L_enquanto_5:
        lw      $t0, -4($fp)            # valor de i
        addiu   $sp, $sp, -4
        sw      $t0, 0($sp)             # empilha o operando esquerdo de <
        li      $t0, 10                 # constante
        lw      $t1, 0($sp)             # desempilha o operando esquerdo de <
        addiu   $sp, $sp, 4
        slt     $t0, $t1, $t0           # <
        beq     $t0, $zero, L_fim_enquanto_5 # condição falsa: sai do laço

        # linha 41: {   output(x[i]);
        lw      $t0, -4($fp)            # valor de i
        li      $a1, 41                 # linha do C-, para a mensagem de erro
        li      $a2, 10                 # elementos de x
        la      $a3, nome_x             # nome do vetor, para a mensagem de erro
        bltz    $t0, erro_indice_fora_do_vetor # índice < 0
        bge     $t0, $a2, erro_indice_fora_do_vetor # índice >= elementos
        sll     $t0, $t0, 2             # índice * 4 (cada int tem 4 bytes)
        la      $t1, g_x                # endereço de x
        add     $t0, $t1, $t0           # endereço de x[índice]
        lw      $t0, 0($t0)             # valor de x[índice]
        move    $a0, $t0                # valor a escrever
        li      $v0, 1                  # syscall 1: escreve um inteiro
        syscall
        li      $a0, 10                 # '\n'
        li      $v0, 11                 # syscall 11: escreve um caractere
        syscall

        # linha 42: i = i + 1; }
        lw      $t0, -4($fp)            # valor de i
        addiu   $sp, $sp, -4
        sw      $t0, 0($sp)             # empilha o operando esquerdo de +
        li      $t0, 1                  # constante
        lw      $t1, 0($sp)             # desempilha o operando esquerdo de +
        addiu   $sp, $sp, 4
        add     $t0, $t1, $t0           # +
        sw      $t0, -4($fp)            # i = $t0
        j       L_enquanto_5            # volta para testar a condição
L_fim_enquanto_5:

f_main_fim:
        # epílogo
        move    $sp, $fp                # descarta as locais
        lw      $fp, 0($sp)             # restaura o $fp de quem chamou
        lw      $ra, 4($sp)             # restaura o endereço de retorno
        addiu   $sp, $sp, 8             # libera $ra e $fp antigo
        jr      $ra                     # volta para quem chamou

# ---- erros em tempo de execução ----
        .data
msg_erro_na_linha: .asciiz "Erro na linha "
msg_acesso: .asciiz ": acesso a "
msg_abre_colchete: .asciiz "["
msg_fora_do_vetor: .asciiz "], fora dos limites do vetor (de 0 a "
msg_fecha_parentese: .asciiz ")\n"
nome_x: .asciiz "x"
        .text

# índice fora do vetor; $t0 = índice, $a1 = linha, $a2 = elementos, $a3 = nome
erro_indice_fora_do_vetor:
        move    $t1, $t0                # guarda o índice ($a0 é usado pelas syscalls)
        la      $a0, msg_erro_na_linha
        li      $v0, 4                  # syscall 4: escreve um texto
        syscall
        move    $a0, $a1
        li      $v0, 1                  # syscall 1: escreve um inteiro
        syscall
        la      $a0, msg_acesso
        li      $v0, 4                  # syscall 4: escreve um texto
        syscall
        move    $a0, $a3
        li      $v0, 4                  # syscall 4: escreve um texto
        syscall
        la      $a0, msg_abre_colchete
        li      $v0, 4                  # syscall 4: escreve um texto
        syscall
        move    $a0, $t1
        li      $v0, 1                  # syscall 1: escreve um inteiro
        syscall
        la      $a0, msg_fora_do_vetor
        li      $v0, 4                  # syscall 4: escreve um texto
        syscall
        addi    $t1, $a2, -1            # último índice válido
        move    $a0, $t1
        li      $v0, 1                  # syscall 1: escreve um inteiro
        syscall
        la      $a0, msg_fecha_parentese
        li      $v0, 4                  # syscall 4: escreve um texto
        syscall
encerrar_com_erro:
        li      $a0, 1                  # código de saída 1: o programa terminou com erro
        li      $v0, 17                 # syscall 17: encerra com código
        syscall
