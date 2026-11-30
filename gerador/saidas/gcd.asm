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
        jr      $ra                     # volta para quem chamou

# ---- função main (linha 11) ----
f_main:
        jr      $ra                     # volta para quem chamou
