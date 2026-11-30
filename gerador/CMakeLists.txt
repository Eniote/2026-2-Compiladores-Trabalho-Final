# Gerador de código MIPS do C- (entrega 3).
# Biblioteca separada para o compilador completo poder chamá-la depois do semântico.
add_library(gerador_lib STATIC
        gerador_mips.cpp
        mars.cpp)

target_include_directories(gerador_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(gerador_lib PUBLIC semantico_lib)
# O MARS fica no repositório, então o caminho do jar é conhecido na compilação.
target_compile_definitions(gerador_lib PRIVATE CAMINHO_DO_MARS="${CMAKE_CURRENT_SOURCE_DIR}/ferramentas/Mars4_5.jar")

# Executável que compila os exemplos e grava o .asm de cada um em gerador/saidas.
add_executable(gerador main.cpp)
target_link_libraries(gerador PRIVATE gerador_lib)
target_compile_definitions(gerador PRIVATE PASTA_DAS_SAIDAS="${CMAKE_CURRENT_SOURCE_DIR}/saidas")
