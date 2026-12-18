cmake_minimum_required(VERSION 3.20)

project(supplier_database
    VERSION 0.1.0
    DESCRIPTION "Supplier and procurement management application"
    LANGUAGES CXX
)

option(SUPPLIER_DATABASE_BUILD_TESTS "Build automated tests" ON)

find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)
pkg_check_modules(PQXX REQUIRED IMPORTED_TARGET libpqxx)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(supplier_database
    src/main.cpp
    src/app/application.cpp
    src/config/database_config.cpp
    src/database/database.cpp
    src/models/supplier.cpp
    src/repositories/supplier_repository.cpp
    src/services/supplier_service.cpp
    src/ui/supplier_console.cpp
    src/ui/input_validation.cpp
    src/ui/terminal.cpp
    src/ui/truck_scene.cpp
)

target_include_directories(supplier_database
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(supplier_database
    PRIVATE
        PkgConfig::PQXX
        Threads::Threads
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

    add_executable(supplier_model_tests
        tests/supplier_model_test.cpp
        src/models/supplier.cpp
    )

    target_include_directories(supplier_model_tests
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    if(MSVC)
        target_compile_options(supplier_model_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(supplier_model_tests PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wconversion
            -Wsign-conversion
        )
    endif()

    add_test(
        NAME supplier_model_tests
        COMMAND supplier_model_tests
    )

    add_executable(input_validation_tests
        tests/input_validation_test.cpp
        src/ui/input_validation.cpp
    )
    target_include_directories(input_validation_tests
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    if(MSVC)
        target_compile_options(input_validation_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(input_validation_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion
        )
    endif()
    add_test(
        NAME input_validation_tests
        COMMAND input_validation_tests
    )
endif()
