# Analisador semântico do C- (entrega 3).
#
# As partes ficam numa biblioteca para que o compilador completo
# (léxico + sintático + semântico + geração de código) possa usá-las.
add_library(semantico_lib STATIC
        arvore.cpp
        erros.cpp
        tabela_simbolos.cpp
        analisador_semantico.cpp
        compilador.cpp
        montar_arvore.cpp
        exemplos.cpp)

target_include_directories(semantico_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# Os fontes têm caracteres UTF-8 (acentos, ├, └).
# O GCC/MinGW já assume UTF-8; o MSVC precisa ser avisado.
if(MSVC)
    target_compile_options(semantico_lib PUBLIC /utf-8)
endif()

# Executável que roda o semântico sobre os programas de exemplo.
add_executable(semantico main.cpp)
target_link_libraries(semantico PRIVATE semantico_lib)
