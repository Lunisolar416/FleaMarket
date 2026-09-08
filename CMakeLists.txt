cmake_minimum_required(VERSION 3.16)

project(FleaMarket LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(gateway)
add_subdirectory(UserService)