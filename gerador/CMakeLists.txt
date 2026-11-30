# Gerador de código MIPS do C- (entrega 3).
# Biblioteca separada para o compilador completo poder chamá-la depois do semântico.
add_library(gerador_lib STATIC
        gerador_mips.cpp)

target_include_directories(gerador_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(gerador_lib PUBLIC semantico_lib)
