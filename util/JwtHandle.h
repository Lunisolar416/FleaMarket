#ifndef JWT_HANDLER_H
#define JWT_HANDLER_H

#include <cstdint>
#include <string>

class JwtHandler
{
  public:
    static std::string generateToken(uint64_t userId);

    // 解析并校验 token，返回用户 id；失败抛 std::runtime_error
    // 注意：绝不能用返回值 -1 表示失败，否则调用方会把“未认证”当成“查不到用户”
    static uint64_t getUserId(const std::string& token);
    static bool isValidToken(const std::string& token);

    // 提取 header 中的 Bearer Token，例如：Authorization: Bearer xxx
    static std::string extractTokenFromHeader(const std::string& authHeader);

  private:
    static const std::string SECRET_KEY;
};

#endif // JWT_HANDLER_H
