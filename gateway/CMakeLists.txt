cmake_minimum_required(VERSION 3.16)

project(gateway)

find_package(Drogon CONFIG REQUIRED)

add_executable(gateway
    src/main.cc
    src/GatewayController.cc
)

target_link_libraries(gateway
    PRIVATE
    Drogon::Drogon
)