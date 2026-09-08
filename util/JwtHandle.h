#ifndef JWT_HANDLER_H
#define JWT_HANDLER_H

#include <string>

class JwtHandler
{
  public:
    static std::string generateToken(int userId);
    static int getUserId(const std::string& token);
    static bool isValidToken(const std::string& token);

    // 提取 header 中的 Bearer Token，例如：Authorization: Bearer xxx
    static std::string extractTokenFromHeader(const std::string& authHeader);

  private:
    static const std::string SECRET_KEY;
};

#endif // JWT_HANDLER_H
