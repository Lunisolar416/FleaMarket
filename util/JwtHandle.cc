#include "JwtHandle.h"
#include <jwt-cpp/jwt.h>

#include <cstdlib>
#include <iostream>
#include <stdexcept>
namespace
{
// 生产环境必须用环境变量覆盖：export FLEA_JWT_SECRET=...（>=32 字节随机值）
// 这里的默认值只是开发用，绝不要带到线上
std::string resolveJwtSecret()
{
    const char* env = std::getenv("FLEA_JWT_SECRET");
    if (env != nullptr && *env != '\0')
    {
        return std::string(env);
    }
    return std::string("lunisolar string token key");
}
}  // namespace

const std::string JwtHandler::SECRET_KEY = resolveJwtSecret();
std::string JwtHandler::generateToken(uint64_t userId)
{
    return jwt::create()
        .set_issuer("lunisolar")
        .set_type("JWS")
        .set_payload_claim("sub", jwt::claim(std::to_string(userId)))
        .set_expires_at(std::chrono::system_clock::now() + std::chrono::hours(1))
        .sign(jwt::algorithm::hs256{SECRET_KEY});
}

uint64_t JwtHandler::getUserId(const std::string& token)
{
    try
    {
        auto decoded_token = jwt::decode(token);

        jwt::verify().allow_algorithm(jwt::algorithm::hs256{SECRET_KEY}).with_issuer("lunisolar").verify(decoded_token);

        return static_cast<uint64_t>(
            std::stoull(decoded_token.get_payload_claim("sub").as_string()));
    }
    catch (const std::exception& e)
    {
        // 必须抛出去：调用方靠这个异常回 401。吞掉会变成 404，前端就不会跳登录页
        throw std::runtime_error(std::string("invalid token: ") + e.what());
    }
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
