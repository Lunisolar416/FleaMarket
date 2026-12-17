find_package(Drogon CONFIG REQUIRED)
find_package(OpenSSL REQUIRED)

add_library(flea_auth STATIC
    AuthUtils.cc
    JwtHandle.cc
)

target_include_directories(flea_auth
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(flea_auth
    PUBLIC
        Drogon::Drogon
        OpenSSL::Crypto
)