cmake_minimum_required(VERSION 3.16)

project(gateway)

find_package(Drogon CONFIG REQUIRED)
find_package(OpenSSL REQUIRED)
add_executable(gateway
    src/main.cc
    src/GatewayController.cc
    ${CMAKE_SOURCE_DIR}/util/JwtHandle.cc
    ${CMAKE_SOURCE_DIR}/util/AuthUtils.cc
)

target_link_libraries(gateway
    PRIVATE
    Drogon::Drogon
    OpenSSL::Crypto
    flea_auth
    blacklists
)