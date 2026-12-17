cmake_minimum_required(VERSION 3.16)

project(authservice LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Drogon CONFIG REQUIRED)
set(Boost_NO_BOOST_CMAKE ON)
find_package(Boost 1.83 REQUIRED COMPONENTS system)

find_package(OpenSSL REQUIRED)

add_executable(authservice
    src/main.cc
    src/AuthController.cc
    src/AuthService.cc
    src/AuthRepository.cc
    src/AuthPlugin.cc
    ${CMAKE_SOURCE_DIR}/models/Users.cc
    ${CMAKE_SOURCE_DIR}/util/hash.cc
    ${CMAKE_SOURCE_DIR}/util/RabbitMq/RabbitMQClient.cc
)

target_link_libraries(authservice
    PRIVATE
    Drogon::Drogon
    OpenSSL::Crypto
    flea_auth
    blacklists
    Boost::system
    amqpcpp
    pthread
    dl
)

target_include_directories(authservice
    PRIVATE
    ${CMAKE_SOURCE_DIR}/util/RabbitMq
)