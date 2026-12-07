cmake_minimum_required(VERSION 3.15)
project(BigIntTests CXX)

add_executable(BigIntTests tests.cpp)

target_compile_features(BigIntTests PRIVATE cxx_std_20)

target_link_libraries(BigIntTests PRIVATE BigInt)