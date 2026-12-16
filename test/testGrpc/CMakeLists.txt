
cmake_minimum_required(VERSION 3.20)
project(AsyncGrpcDemo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Protobuf CONFIG REQUIRED)
find_package(gRPC CONFIG REQUIRED)

set(PROTO_FILE "${CMAKE_CURRENT_SOURCE_DIR}/warehouse.proto")
set(GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")

file(MAKE_DIRECTORY "${GENERATED_DIR}")

set(PROTO_SRC "${GENERATED_DIR}/warehouse.pb.cc")
set(PROTO_HDR "${GENERATED_DIR}/warehouse.pb.h")
set(GRPC_SRC "${GENERATED_DIR}/warehouse.grpc.pb.cc")
set(GRPC_HDR "${GENERATED_DIR}/warehouse.grpc.pb.h")


add_custom_command(
    OUTPUT
        "${PROTO_SRC}"
        "${PROTO_HDR}"
        "${GRPC_SRC}"
        "${GRPC_HDR}"

    COMMAND
        $<TARGET_FILE:protobuf::protoc>

    ARGS
        --proto_path=${CMAKE_CURRENT_SOURCE_DIR}
        --cpp_out=${GENERATED_DIR}
        --grpc_out=${GENERATED_DIR}
        --plugin=protoc-gen-grpc=$<TARGET_FILE:gRPC::grpc_cpp_plugin>
        warehouse.proto

    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"

    DEPENDS
        "${PROTO_FILE}"

    VERBATIM
)

add_library(warehouse_proto
    "${PROTO_SRC}"
    "${GRPC_SRC}"
)

target_include_directories(warehouse_proto
    PUBLIC "${GENERATED_DIR}"
)

target_link_libraries(warehouse_proto
    PUBLIC
        protobuf::libprotobuf
        gRPC::grpc++
)

add_executable(warehouse_server server.cpp)
target_link_libraries(warehouse_server PRIVATE warehouse_proto)

add_executable(auth_client client.cpp)
target_link_libraries(auth_client PRIVATE warehouse_proto)
