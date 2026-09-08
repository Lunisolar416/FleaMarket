cmake_minimum_required(VERSION 3.16)

project(userservice)

find_package(Drogon CONFIG REQUIRED)

add_executable(userservice
    src/main.cc
    src/UserController.cc
)

target_link_libraries(userservice
    PRIVATE
    Drogon::Drogon
)