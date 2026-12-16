
cmake_minimum_required(VERSION 3.20)

project(KafkaCppDemo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)
pkg_check_modules(RDKAFKA REQUIRED IMPORTED_TARGET rdkafka++)

add_executable(kafka_producer producer.cc)
target_link_libraries(kafka_producer PRIVATE PkgConfig::RDKAFKA)

add_executable(kafka_consumer consumer.cc)
target_link_libraries(kafka_consumer PRIVATE PkgConfig::RDKAFKA)
