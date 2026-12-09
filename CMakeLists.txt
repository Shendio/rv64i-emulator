cmake_minimum_required(VERSION 4.0)

project(rv64i-emulator)

add_executable(rv64i-emulator src/main.cpp)
target_compile_features(rv64i-emulator PRIVATE cxx_std_23)
