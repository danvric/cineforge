cmake_minimum_required(VERSION 3.20)
project(CineForge LANGUAGES CXX)

add_library(cineforge src/cineforge.cpp)
target_include_directories(cineforge PUBLIC include)
target_compile_features(cineforge PUBLIC cxx_std_20)

add_executable(ball examples/ball.cpp)
target_link_libraries(ball PRIVATE cineforge)
