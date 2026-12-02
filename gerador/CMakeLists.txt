# Gerador de código MIPS do C- (entrega 3).
# Biblioteca separada para o compilador completo poder chamá-la depois do semântico.
add_library(gerador_lib STATIC
        gerador_mips.cpp
        mars.cpp
        arvores_gerador.cpp)

target_include_directories(gerador_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(gerador_lib PUBLIC semantico_lib)
# O MARS fica no repositório, então o caminho do jar é conhecido na compilação.
target_compile_definitions(gerador_lib PRIVATE CAMINHO_DO_MARS="${CMAKE_CURRENT_SOURCE_DIR}/ferramentas/Mars4_5.jar")

# Executável que compila os exemplos e grava o .asm de cada um em gerador/saidas.
add_executable(gerador main.cpp)
target_link_libraries(gerador PRIVATE gerador_lib)
target_compile_definitions(gerador PRIVATE PASTA_DAS_SAIDAS="${CMAKE_CURRENT_SOURCE_DIR}/saidas")

# Testes: geram o .asm de cada programa de gerador/testes e rodam no MARS com entradas fixas.
add_executable(testes_gerador testes.cpp)
target_link_libraries(testes_gerador PRIVATE gerador_lib)
target_compile_definitions(testes_gerador PRIVATE
        PASTA_DOS_TESTES="${CMAKE_CURRENT_SOURCE_DIR}/testes"
        # Não pode ter o nome do executável: fora do Windows ele não tem .exe e os dois colidiriam.
        PASTA_TEMPORARIA="${CMAKE_CURRENT_BINARY_DIR}/arquivos_dos_testes")
