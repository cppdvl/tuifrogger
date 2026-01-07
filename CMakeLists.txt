cmake_minimum_required(VERSION 3.17)
project(tuifrogger VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(tuifrogger tuifrogger.cpp)
target_compile_features(tuifrogger PRIVATE cxx_std_20)
