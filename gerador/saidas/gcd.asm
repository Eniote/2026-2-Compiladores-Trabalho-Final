# Programa C- "gcd" compilado para MIPS.
# Para executar, na raiz do repositório:
#   java -jar gerador/ferramentas/Mars4_5.jar nc gerador/saidas/gcd.asm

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
        lw      $t0, 8($fp)             # valor de u
        addiu   $sp, $sp, -4
        sw      $t0, 0($sp)             # empilha o operando esquerdo de -
        lw      $t0, 8($fp)             # valor de u
        addiu   $sp, $sp, -4
        sw      $t0, 0($sp)             # empilha o operando esquerdo de /
        lw      $t0, 12($fp)            # valor de v
        lw      $t1, 0($sp)             # desempilha o operando esquerdo de /
        addiu   $sp, $sp, 4
        li      $a1, 7                  # linha do C-, para a mensagem de erro
        beq     $t0, $zero, erro_divisao_por_zero # divisor zero: encerra com erro
        div     $t1, $t0                # /: o quociente fica em lo
        mflo    $t0
        addiu   $sp, $sp, -4
        sw      $t0, 0($sp)             # empilha o operando esquerdo de *
        lw      $t0, 12($fp)            # valor de v
        lw      $t1, 0($sp)             # desempilha o operando esquerdo de *
        addiu   $sp, $sp, 4
        mul     $t0, $t1, $t0           # *
        lw      $t1, 0($sp)             # desempilha o operando esquerdo de -
        addiu   $sp, $sp, 4
        sub     $t0, $t1, $t0           # -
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
        addiu   $sp, $sp, -8            # espaço para os argumentos de gcd
        lw      $t0, -4($fp)            # valor de x
        sw      $t0, 0($sp)             # 1º argumento
        lw      $t0, -8($fp)            # valor de y
        sw      $t0, 4($sp)             # 2º argumento
        jal     f_gcd                   # chama gcd
        addiu   $sp, $sp, 8             # descarta os argumentos
        move    $t0, $v0                # valor devolvido por gcd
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

# ---- erros em tempo de execução ----
        .data
msg_erro_na_linha: .asciiz "Erro na linha "
msg_divisao: .asciiz ": tentativa de dividir por zero\n"
        .text

# divisão por zero; $a1 = linha
erro_divisao_por_zero:
        la      $a0, msg_erro_na_linha
        li      $v0, 4                  # syscall 4: escreve um texto
        syscall
        move    $a0, $a1
        li      $v0, 1                  # syscall 1: escreve um inteiro
        syscall
        la      $a0, msg_divisao
        li      $v0, 4                  # syscall 4: escreve um texto
        syscall
        j       encerrar_com_erro
encerrar_com_erro:
        li      $a0, 1                  # código de saída 1: o programa terminou com erro
        li      $v0, 17                 # syscall 17: encerra com código
        syscall
