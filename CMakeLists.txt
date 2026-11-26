cmake_minimum_required(VERSION 3.10)
project(ALF_EWG)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include_directories(include)
add_executable(alf_ewg src/main.cpp src/ALF-EWG.cpp)
