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
        jr      $ra                     # volta para quem chamou

# ---- função sort (linha 19) ----
f_sort:
        jr      $ra                     # volta para quem chamou

# ---- função main (linha 32) ----
f_main:
        jr      $ra                     # volta para quem chamou
