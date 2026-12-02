# Léxico (Flex) e sintático (Bison) do C-.
# Os .cpp gerados ficam na pasta de build, e não no repositório.
bison_target(Sintatico sintatico.y ${CMAKE_CURRENT_BINARY_DIR}/sintatico.tab.cpp
        DEFINES_FILE ${CMAKE_CURRENT_BINARY_DIR}/sintatico.tab.h)
flex_target(Lexico lexer.l ${CMAKE_CURRENT_BINARY_DIR}/lexer.cpp)
add_flex_bison_dependency(Lexico Sintatico)

# Biblioteca com o léxico e o sintático, para o compilador completo usar.
# O ast.c é compilado como C++, como o código gerado pelo Bison que o usa.
set_source_files_properties(ast.c PROPERTIES LANGUAGE CXX)
add_library(sintatico_lib STATIC
        ${BISON_Sintatico_OUTPUTS}
        ${FLEX_Lexico_OUTPUTS}
        ast.c)
target_include_directories(sintatico_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})

# Lista os tokens do common_files/input.txt (entrega 1).
add_executable(with_lexer main.cpp)
target_link_libraries(with_lexer PRIVATE sintatico_lib common_lib)
