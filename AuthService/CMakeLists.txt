cmake_minimum_required(VERSION 3.16)

project(authservice)

find_package(Drogon CONFIG REQUIRED)

add_executable(authservice
    src/main.cc
    src/AuthController.cc
    src/AuthService.cc
    src/AuthRepository.cc
    ${CMAKE_SOURCE_DIR}/models/Users.cc
    ${CMAKE_SOURCE_DIR}/util/hash.cc
)

target_link_libraries(authservice
    PRIVATE
    Drogon::Drogon
)