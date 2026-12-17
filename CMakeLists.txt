cmake_minimum_required(VERSION 3.16)

project(FleaMarket LANGUAGES CXX)

configure_file(
    "${CMAKE_SOURCE_DIR}/start.sh.in"
    "${CMAKE_BINARY_DIR}/start.sh"
    COPYONLY
)

file(
    CHMOD "${CMAKE_BINARY_DIR}/start.sh"
    PERMISSIONS
        OWNER_READ OWNER_WRITE OWNER_EXECUTE
        GROUP_READ GROUP_EXECUTE
        WORLD_READ WORLD_EXECUTE
)


set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


# 公共基础模块
add_subdirectory(util)
add_subdirectory(util/TokenBlacklist)
add_subdirectory(test/testBlacklist)
# 微服务

add_subdirectory(gateway)
add_subdirectory(AuthService)
add_subdirectory(UserService)
add_subdirectory(InventoryService)