#include "TokenBlacklist.h"

#include <chrono>
#include <drogon/nosql/RedisClient.h>
#include <drogon/nosql/RedisResult.h>
#include <exception>

namespace
{
// Redis Key 前缀
constexpr const char* REDIS_KEY_PREFIX = "flea:auth:blacklist:";

// 安全执行回调，避免用户回调中的异常传播到 Drogon 事件循环
template <typename Callback, typename Result>
void invokeCallbackSafely(const Callback& callback, Result result) noexcept
{
    if (!callback)
    {
        return;
    }

    try
    {
        callback(result);
    }
    catch (...)
    {
        // 不允许业务回调异常影响 Redis 事件循环
    }
}
} // namespace

TokenBlackList::TokenBlackList(const std::shared_ptr<drogon::nosql::RedisClient>& redisClient)
    : m_redisClient(redisClient)
{
}
std::string TokenBlackList::makeKey(const std::string& jti)
{
    return std::string(REDIS_KEY_PREFIX) + jti;
}

bool TokenBlackList::isValidJti(const std::string& jti)
{ // 当前 JwtHandler 生成的是 32 位十六进制 jti。
    // 这里允许一定范围内的字母、数字、下划线和连字符，
    // 方便将来调整 jti 格式。
    if (jti.empty() || jti.size() > 128)
    {
        return false;
    }

    for (unsigned char ch : jti)
    {
        if (!std::isalnum(ch) && ch != '-' && ch != '_')
        {
            return false;
        }
    }

    return true;
}

// 检查token是否被撤销，回调函数返回BlacklistStatus枚举值
void TokenBlackList::isRevoked(const std::string& jti, CheckCallback callback)
{
    if (!isValidJti(jti))
    {
        invokeCallbackSafely(callback, BlacklistStatus::Error);
        return;
    }

    if (!m_redisClient)
    {
        invokeCallbackSafely(callback, BlacklistStatus::Error);
        return;
    }
    const std::string key = makeKey(jti);

    m_redisClient->execCommandAsync(
        [callback](const drogon::nosql::RedisResult& result)
        {
            BlacklistStatus status = BlacklistStatus::Error;
            try
            {
                if (result.type() == drogon::nosql::RedisResultType::kInteger)
                {
                    const auto value = result.asInteger();
                    if (value == 0)
                    {
                        status = BlacklistStatus::NotRevoked;
                    }
                    else if (value == 1)
                    {
                        status = BlacklistStatus::Revoked;
                    }
                    else if (value == 1)
                    {
                        status = BlacklistStatus::Revoked;
                    }
                }
            }
            catch (...)
            {
                status = BlacklistStatus::Error;
            }
            invokeCallbackSafely(callback, status);
        },
        [callback](const std::exception&)
        { invokeCallbackSafely(callback, BlacklistStatus::Error); }, "EXISTS %s", key.c_str());
}

// 将token加入黑名单
void TokenBlackList::revoke(const std::string& jti, int64_t expiresAt, RevokeCallback callback)
{
    // 1. 检查 jti 是否合法
    if (!isValidJti(jti))
    {
        invokeCallbackSafely(callback, RevokeStatus::InvalidJti);
        return;
    }
    // 2. 检查 Redis Client 是否存在
    if (!m_redisClient)
    {
        invokeCallbackSafely(callback, RevokeStatus::Error);
        return;
    }
    // 3. 获取当前 Unix 时间（秒）
    const auto now = std::chrono::duration_cast<std::chrono::seconds>(
                         std::chrono::system_clock::now().time_since_epoch())
                         .count();
    // 4. 计算 Token 剩余有效时间
    const int64_t ttl = expiresAt - now;
    // Token 已过期，不需要再写入黑名单
    if (ttl <= 0)
    {
        invokeCallbackSafely(callback, RevokeStatus::InvalidExpiration);
        return;
    }
    // 5. 构造 Redis Key
    const std::string key = makeKey(jti);
    // 6. 异步执行 Redis 命令
    m_redisClient->execCommandAsync(
        [callback](const drogon::nosql::RedisResult& result)
        {
            RevokeStatus status = RevokeStatus::Error;
            try
            {
                // Redis SET 命令成功时返回 OK
                if (result.type() == drogon::nosql::RedisResultType::kStatus &&
                    result.asString() == "OK")
                {
                    status = RevokeStatus::Success;
                }
            }
            catch (...)
            {
                status = RevokeStatus::Error;
            }
            invokeCallbackSafely(callback, status);
        },
        [callback](const std::exception&) { invokeCallbackSafely(callback, RevokeStatus::Error); },
        "SET %s 1 EX %lld", key.c_str(), static_cast<long long>(ttl));
}