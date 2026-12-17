#include "JwtHandle.h"
#include <exception>
#include <jwt-cpp/jwt.h>

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <jwt-cpp/traits/kazuho-picojson/defaults.h>
#include <openssl/rand.h>
#include <sstream>
#include <stdexcept>
#include <string_view>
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
// 生成 128 bit 随机 jti
std::string generateJti()
{
    std::array<unsigned char, 16> bytes{};

    if (RAND_bytes(bytes.data(), static_cast<int>(bytes.size())) != 1)
    {
        throw std::runtime_error("Failed to generate JWT ID");
    }

    std::ostringstream oss;

    for (const auto byte : bytes)
    {
        oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<unsigned int>(byte);
    }

    return oss.str();
}

// 获取当前 Unix 时间戳
int64_t currentTimestamp()
{
    return std::chrono::duration_cast<std::chrono::seconds>(
               std::chrono::system_clock::now().time_since_epoch())
        .count();
}

} // namespace

const std::string JwtHandler::SECRET_KEY = resolveJwtSecret();
std::string JwtHandler::generateToken(uint64_t userId)
{
    const auto now = std::chrono::system_clock::now();

    const auto expiresAt = now + std::chrono::hours(1);

    const std::string jti = generateJti();

    return jwt::create()
        .set_issuer("lunisolar")
        .set_type("JWS")
        .set_issued_at(now)
        .set_expires_at(expiresAt)
        .set_payload_claim("sub", jwt::claim(std::to_string(userId)))
        .set_payload_claim("jti", jwt::claim(jti))
        .sign(jwt::algorithm::hs256{SECRET_KEY});
}
JwtClaims JwtHandler::verify(const std::string& token)
{
    try
    {
        auto decoded = jwt::decode(token);
        jwt::verify()
            .allow_algorithm(jwt::algorithm::hs256{SECRET_KEY})
            .with_issuer("lunisolar")
            .verify(decoded);
        JwtClaims claims;
        // 用户 ID
        claims.userId = std::stoull(decoded.get_payload_claim("sub").as_string());

        // JWT 唯一标识
        claims.jti = decoded.get_payload_claim("jti").as_string();

        // 签发时间
        claims.issuedAt = std::chrono::duration_cast<std::chrono::seconds>(
                              decoded.get_issued_at().time_since_epoch())
                              .count();

        // 过期时间
        claims.expiresAt = std::chrono::duration_cast<std::chrono::seconds>(
                               decoded.get_expires_at().time_since_epoch())
                               .count();
        // 二次检查必要字段
        if (claims.userId == 0 || claims.jti.empty() || claims.expiresAt <= 0 ||
            claims.issuedAt <= 0)
        {
            throw std::runtime_error("Invalid JWT claims");
        }

        return claims;
    }
    catch (const std::exception& e)
    {
        throw std::runtime_error(std::string("Invalid token: ") + e.what());
    }
}
uint64_t JwtHandler::getUserId(const std::string& token)
{
    return verify(token).userId;
}

bool JwtHandler::isValidToken(const std::string& token)
{
    try
    {
        verify(token);
        return true;
    }
    catch (...)
    {
        return false;
    }
}

std::string JwtHandler::extractTokenFromHeader(const std::string& authHeader)
{
    constexpr std::string_view prefix = "Bearer ";

    if (authHeader.size() <= prefix.size() || authHeader.compare(0, prefix.size(), prefix) != 0)
    {
        return {};
    }

    return authHeader.substr(prefix.size());
}