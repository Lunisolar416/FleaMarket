#ifndef JWT_HANDLER_H
#define JWT_HANDLER_H

#include <cstdint>
#include <string>

struct JwtClaims
{
    uint64_t userId = 0;
    // JWT 唯一标识
    std::string jti;
    // 签发时间，Unix 时间戳，秒
    int64_t issuedAt = 0;
    // 过期时间，Unix 时间戳，秒
    int64_t expiresAt = 0;
};

class JwtHandler
{
  public:
    static std::string generateToken(uint64_t userId);

    // 解析并校验 token，返回用户 id；失败抛 std::runtime_error
    // 注意：绝不能用返回值 -1 表示失败，否则调用方会把“未认证”当成“查不到用户”
    static uint64_t getUserId(const std::string& token);

    /*
    verify() 需要完成：
    1. 验证 JWT 签名。
    2. 检查算法是否符合预期，禁止接受未签名 Token。
    3. 检查 exp 是否过期。
    4. 检查 iat 是否合理。
    5. 解析 userId。
    6. 解析 jti。
    7. 确保 jti 非空且符合预期格式。
    */
    static JwtClaims verify(const std::string& token);

    static bool isValidToken(const std::string& token);

    // 提取 header 中的 Bearer Token，例如：Authorization: Bearer xxx
    static std::string extractTokenFromHeader(const std::string& authHeader);

  private:
    static const std::string SECRET_KEY;
};

#endif // JWT_HANDLER_H
