cmake_minimum_required(VERSION 3.20)
project(FlexWorkspace)

set(CMAKE_CXX_STANDARD 26)

if(WIN32)
    # Retrieve dependencies once for the entire workspace
    include(FetchContent)
    FetchContent_Declare(
            win_flex_bison
            URL https://github.com/lexxmark/winflexbison/releases/download/v2.5.25/win_flex_bison-2.5.25.zip
    )
    FetchContent_MakeAvailable(win_flex_bison)

    # Assign the executable path. Subdirectories will inherit this variable.
    set(FLEX_EXECUTABLE "${win_flex_bison_SOURCE_DIR}/win_flex.exe")
    set(BISON_EXECUTABLE "${win_flex_bison_SOURCE_DIR}/win_bison.exe")
endif()
# Fora do Windows, o flex e o bison instalados no sistema (ex.: apt install flex bison).
# O sintatico.y precisa do bison 3.6 ou mais novo (%define parse.error custom).
find_package(FLEX REQUIRED)
find_package(BISON 3.6 REQUIRED)

# Initialize the shared library first
add_subdirectory(common_lib)

# Initialize subprojects
add_subdirectory(env_test)
add_subdirectory(no_lexer)
add_subdirectory(with_lexer)
add_subdirectory(diagrams)
add_subdirectory(parser_ll1)
add_subdirectory(semantico)
add_subdirectory(gerador)
add_subdirectory(compilador)
