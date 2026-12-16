cmake_minimum_required(VERSION 3.16)

project(userservice)

find_package(Drogon CONFIG REQUIRED)

add_executable(userservice
    src/main.cc
    src/UserController.cc
    src/UserService.cc
    src/UserRepository.cc
    ${CMAKE_SOURCE_DIR}/util/JwtHandle.cc
    ${CMAKE_SOURCE_DIR}/util/hash.cc
    ${CMAKE_SOURCE_DIR}/models/Users.cc
)

target_link_libraries(userservice
    PRIVATE
    Drogon::Drogon
)