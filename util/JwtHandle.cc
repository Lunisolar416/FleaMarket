#include "JwtHandle.h"
#include <jwt-cpp/jwt.h>

#include <iostream>
const std::string JwtHandler::SECRET_KEY = "lunisolar string token key";
std::string JwtHandler::generateToken(int userId)
{
    return jwt::create()
        .set_issuer("lunisolar")
        .set_type("JWS")
        .set_payload_claim("sub", jwt::claim(std::to_string(userId)))
        .set_expires_at(std::chrono::system_clock::now() + std::chrono::hours(1))
        .sign(jwt::algorithm::hs256{SECRET_KEY});
}

int JwtHandler::getUserId(const std::string& token)
{
    try
    {
        auto decoded_token = jwt::decode(token);

        jwt::verify().allow_algorithm(jwt::algorithm::hs256{SECRET_KEY}).with_issuer("lunisolar").verify(decoded_token);

        return std::stoi(decoded_token.get_payload_claim("sub").as_string());
    }
    catch (const std::exception& e)
    {
        std::cerr << "Token expired: " << e.what() << std::endl;
    }

    return -1;
}

bool JwtHandler::isValidToken(const std::string& token)
{
    try
    {
        auto decoded = jwt::decode(token);
        jwt::verify().allow_algorithm(jwt::algorithm::hs256{SECRET_KEY}).with_issuer("lunisolar").verify(decoded);
        return true;
    }
    catch (...)
    {
        return false;
    }
}

std::string JwtHandler::extractTokenFromHeader(const std::string& authHeader)
{
    const std::string prefix = "token=";
    if (authHeader.substr(0, prefix.size()) == prefix)
    {
        return authHeader.substr(prefix.size());
    }
    return "";
}
