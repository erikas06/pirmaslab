
cmake_minimum_required(VERSION 3.16)

project(pirmaslab VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(programa
    main.cpp
    studentas.cpp
    failai.cpp
)

if(MSVC)
    target_compile_options(programa PRIVATE /W4)
else()
    target_compile_options(programa PRIVATE -Wall -Wextra)
endif()
