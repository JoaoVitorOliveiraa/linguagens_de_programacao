# ============================================================
# Arquivo: CMakeLists.txt
# Descricao: Alternativa ao Makefile para compilar o Sistema de
#            Analise Financeira Empresarial com CMake.
# Uso (dentro da pasta "Projeto Final"):
#     cmake -S . -B build
#     cmake --build build
#     ./build/analise_financeira        (execute a partir desta pasta)
# ============================================================

cmake_minimum_required(VERSION 3.16)
project(AnaliseFinanceira LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT MSVC)
    add_compile_options(-Wall)
endif()

# Python: o componente "Development.Embed" fornece Python.h e a
# biblioteca libpython para embutir o interpretador no C++.
find_package(Python3 REQUIRED COMPONENTS Interpreter Development.Embed)

# SQLite3
find_package(SQLite3 REQUIRED)

add_executable(analise_financeira
    main.cpp
    gerenciador_financeiro.cpp
    perfil_financeiro.cpp
)

target_link_libraries(analise_financeira PRIVATE Python3::Python SQLite::SQLite3)

message(STATUS "Python usado: ${Python3_EXECUTABLE} (${Python3_VERSION})")
