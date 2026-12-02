# Léxico (Flex) e sintático (Bison) do C-.
# Os .cpp gerados ficam na pasta de build, e não no repositório.
bison_target(Sintatico sintatico.y ${CMAKE_CURRENT_BINARY_DIR}/sintatico.tab.cpp
        DEFINES_FILE ${CMAKE_CURRENT_BINARY_DIR}/sintatico.tab.h)
flex_target(Lexico lexer.l ${CMAKE_CURRENT_BINARY_DIR}/lexer.cpp)
add_flex_bison_dependency(Lexico Sintatico)

# Biblioteca com o léxico e o sintático, para o compilador completo usar.
# O sintático monta a árvore do contrato (semantico/arvore.h).
add_library(sintatico_lib STATIC
        ${BISON_Sintatico_OUTPUTS}
        ${FLEX_Lexico_OUTPUTS})
target_include_directories(sintatico_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(sintatico_lib PUBLIC semantico_lib)

# Lista os tokens do common_files/input.txt (entrega 1).
add_executable(with_lexer main.cpp)
target_link_libraries(with_lexer PRIVATE sintatico_lib common_lib)

# Testes: a árvore que o parser monta para os .cm de semantico/testes e gerador/testes
# tem de ser igual à árvore montada à mão para o mesmo programa.
add_executable(testes_sintatico testes.cpp)
target_link_libraries(testes_sintatico PRIVATE sintatico_lib gerador_lib)
target_compile_definitions(testes_sintatico PRIVATE
        PASTA_TESTES_SEMANTICO="${CMAKE_SOURCE_DIR}/semantico/testes"
        PASTA_TESTES_GERADOR="${CMAKE_SOURCE_DIR}/gerador/testes")
