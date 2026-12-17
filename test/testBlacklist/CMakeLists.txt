find_package(Drogon CONFIG REQUIRED)


add_executable(TokenBlacklistTest
    testBlacklist.cc
)

target_link_libraries(TokenBlacklistTest
    PRIVATE
        blacklists
        Drogon::Drogon
)