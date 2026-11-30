# Programa C- "ordenacao" compilado para MIPS.
# Para executar: java -jar Mars4_5.jar nc ordenacao.asm

        .data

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

        # linha 38: sort(x, 0, 10);

        # linha 39: i = 0;
        li      $t0, 0                  # constante
        sw      $t0, -4($fp)            # i = $t0

f_main_fim:
        # epílogo
        move    $sp, $fp                # descarta as locais
        lw      $fp, 0($sp)             # restaura o $fp de quem chamou
        lw      $ra, 4($sp)             # restaura o endereço de retorno
        addiu   $sp, $sp, 8             # libera $ra e $fp antigo
        jr      $ra                     # volta para quem chamou
