cmake_minimum_required(VERSION 3.20)

project(supplier_database
    VERSION 0.1.0
    DESCRIPTION "Supplier and procurement management application"
    LANGUAGES CXX
)

option(SUPPLIER_DATABASE_BUILD_TESTS "Build automated tests" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(supplier_database
    src/main.cpp
    src/app/application.cpp
    src/config/database_config.cpp
)

target_include_directories(supplier_database
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(supplier_database PRIVATE /W4 /permissive-)
else()
    target_compile_options(supplier_database PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wsign-conversion
    )
endif()

if(SUPPLIER_DATABASE_BUILD_TESTS)
    include(CTest)
    enable_testing()
endif()
