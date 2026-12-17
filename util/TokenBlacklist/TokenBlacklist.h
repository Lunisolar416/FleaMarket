#ifndef TOKEN_BLACKLIST_H
#define TOKEN_BLACKLIST_H

#include <drogon/drogon.h>
#include <drogon/nosql/RedisClient.h>
#include <drogon/orm/DbClient.h>
#include <functional>
#include <memory>

namespace drogon::nosql
{
class RedisClient;
}

enum class BlacklistStatus
{
    NotRevoked, // Token 没有被撤销
    Revoked,    // Token 已被撤销
    Error       // Redis 查询失败
};
enum class RevokeStatus
{
    Success,           // 撤销成功
    InvalidJti,        // jti 不合法
    InvalidExpiration, // Token 已过期或过期时间无效
    Error              // Redis 写入失败
};

class TokenBlackList
{
  public:
    using CheckCallback = std::function<void(BlacklistStatus)>;
    using RevokeCallback = std::function<void(RevokeStatus)>;

    explicit TokenBlackList(const std::shared_ptr<drogon::nosql::RedisClient>& redisClient);

    // 检查token是否被撤销，回调函数返回BlacklistStatus枚举值
    void isRevoked(const std::string& jti, CheckCallback callback);
    // 将token加入黑名单，设置过期时间为expirationSeconds秒
    void revoke(const std::string& jti, int64_t expiresAt, RevokeCallback callback);

  private:
    // 生成 Redis Key
    static std::string makeKey(const std::string& jti);

    // 验证 jti 格式
    static bool isValidJti(const std::string& jti);

  private:
    std::shared_ptr<drogon::nosql::RedisClient> m_redisClient;
};

#endif // TOKEN_BLACKLIST_H