cmake_minimum_required(VERSION 3.16)

project(inventoryservice LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Drogon CONFIG REQUIRED)
set(Boost_NO_BOOST_CMAKE ON)
find_package(Boost 1.83 REQUIRED COMPONENTS system)
add_executable(inventoryservice 
    src/main.cc
    src/InventoryController.cc
    src/InventoryService.cc
    src/InventoryRepository.cc
    src/InventoryPlugin.cc
    ${CMAKE_SOURCE_DIR}/models/Users.cc
    ${CMAKE_SOURCE_DIR}/models/PlayerStashes.cc
    ${CMAKE_SOURCE_DIR}/util/hash.cc
    ${CMAKE_SOURCE_DIR}/util/JwtHandle.cc
    ${CMAKE_SOURCE_DIR}/util/RabbitMq/RabbitMQClient.cc
)

target_link_libraries(inventoryservice
    PRIVATE
    /usr/include/jsoncpp
    Drogon::Drogon
    Boost::system
    amqpcpp
    pthread
    dl
)

target_include_directories(inventoryservice
    PRIVATE
    ${CMAKE_SOURCE_DIR}/util/RabbitMq
)