# Programa C- "gcd" compilado para MIPS.
# Para executar: java -jar Mars4_5.jar nc gcd.asm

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

f_gcd_fim:
        # epílogo
        move    $sp, $fp                # descarta as locais
        lw      $fp, 0($sp)             # restaura o $fp de quem chamou
        lw      $ra, 4($sp)             # restaura o endereço de retorno
        addiu   $sp, $sp, 8             # libera $ra e $fp antigo
        jr      $ra                     # volta para quem chamou

# ---- função main (linha 11) ----
f_main:
        # prólogo
        addiu   $sp, $sp, -8            # espaço para $ra e $fp antigo
        sw      $ra, 4($sp)             # salva o endereço de retorno
        sw      $fp, 0($sp)             # salva o $fp de quem chamou
        move    $fp, $sp                # $fp aponta para o quadro desta função
        addiu   $sp, $sp, -8            # reserva 8 bytes para as locais

        # linha 14: x = input(); y = input();
        li      $v0, 5                  # syscall 5: lê um inteiro
        syscall
        move    $t0, $v0                # valor lido
        sw      $t0, -4($fp)            # x = $t0
        li      $v0, 5                  # syscall 5: lê um inteiro
        syscall
        move    $t0, $v0                # valor lido
        sw      $t0, -8($fp)            # y = $t0

        # linha 15: output(gcd(x, y));
        move    $a0, $t0                # valor a escrever
        li      $v0, 1                  # syscall 1: escreve um inteiro
        syscall
        li      $a0, 10                 # '\n'
        li      $v0, 11                 # syscall 11: escreve um caractere
        syscall

f_main_fim:
        # epílogo
        move    $sp, $fp                # descarta as locais
        lw      $fp, 0($sp)             # restaura o $fp de quem chamou
        lw      $ra, 4($sp)             # restaura o endereço de retorno
        addiu   $sp, $sp, 8             # libera $ra e $fp antigo
        jr      $ra                     # volta para quem chamou
