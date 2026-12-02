# Compilador completo do C- (entrega 3): o driver que liga as etapas, como o main.c do TINY.
#   léxico e sintático (with_lexer) -> semântico -> geração de MIPS -> MARS
add_executable(compilador
        main.cpp
        origem_da_arvore.cpp
        execucao.cpp)
target_link_libraries(compilador PRIVATE sintatico_lib gerador_lib)

# Testes de ponta a ponta: rodam o executável compilador em cada programa, como um usuário rodaria.
add_executable(testes_compilador testes.cpp)
target_link_libraries(testes_compilador PRIVATE gerador_lib)  # mars_disponivel()
add_dependencies(testes_compilador compilador)
target_compile_definitions(testes_compilador PRIVATE
        CAMINHO_DO_COMPILADOR="$<TARGET_FILE:compilador>"
        PASTA_TESTES_SEMANTICO="${CMAKE_SOURCE_DIR}/semantico/testes"
        PASTA_TESTES_GERADOR="${CMAKE_SOURCE_DIR}/gerador/testes"
        PASTA_COMMON_FILES="${CMAKE_SOURCE_DIR}/common_files"
        # Não pode ter o nome do executável: fora do Windows ele não tem .exe e os dois colidiriam.
        PASTA_TEMPORARIA="${CMAKE_CURRENT_BINARY_DIR}/arquivos_dos_testes")
