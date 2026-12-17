find_package(Drogon CONFIG REQUIRED)


add_library(blacklists STATIC
    TokenBlacklist.cc
)

target_include_directories(blacklists
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(blacklists
    PUBLIC
        Drogon::Drogon
)