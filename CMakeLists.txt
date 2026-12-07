cmake_minimum_required(VERSION 3.15)
project(BigInt VERSION 1.0.0 LANGUAGES CXX)

add_library(BigInt
    src/bigint.cpp
    include/bigint.hpp
)

target_compile_features(BigInt PUBLIC cxx_std_23)
set_target_properties(BigInt PROPERTIES CXX_EXTENSIONS OFF)

target_include_directories(BigInt
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

include(CTest)

if (BUILD_TESTING)
    add_executable(BigIntTests
        tests/tests.cpp
    )

    target_link_libraries(BigIntTests PRIVATE BigInt)

    add_test(NAME BigIntTests COMMAND BigIntTests)
endif()