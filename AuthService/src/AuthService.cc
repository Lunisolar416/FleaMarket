#include "../include/AuthService.h"
#include "../../util/JwtHandle.h"
#include "../../util/hash.h"
#include "../include/AuthPlugin.h"
#include "TokenBlacklist.h"
#include <cstdint>
#include <exception>
#include <json/value.h>
#include <trantor/utils/Logger.h>

const uint64_t INVENTORY_WIDTH = 20;
const uint64_t INVENTORY_HEIGHT = 60;

AuthService::AuthService(const drogon::orm::DbClientPtr& dbclient) : m_userRepository(dbclient) {}
AuthService::~AuthService() {}
const char* AuthService::getRegisterMessage(RegisterResult result)
{
    switch (result)
    {
    case RegisterResult::Success:
        return "User registered successfully";
    case RegisterResult::UsernameExists:
        return "Username already exists";
    case RegisterResult::EmailExists:
        return "Email already exists";
    case RegisterResult::InvalidUsername:
        return "Invalid username";
    case RegisterResult::InvalidEmail:
        return "Invalid email";
    case RegisterResult::InvalidPassword:
        return "Invalid password";
    case RegisterResult::DatabaseError:
        return "Database error";
    default:
        return "Unknown error";
    }
}
const char* AuthService::getLoginMessage(LoginResult result)
{
    switch (result)
    {
    case LoginResult::Success:
        return "login successfully";
    case LoginResult::InvalidPassword:
        return "wrong password";
    case LoginResult::UserNotFound:
        return "user does't exist,please register first";
    case LoginResult::DatabaseError:
        return "Database Error!";
    case LoginResult::InvalidCredentials:
        return "Credentials error";
    default:
        return "unkown error";
    }
}
RegisterResult AuthService::registerUser(const std::string& username, const std::string& email,
                                         const std::string& password, const std::string& nickname)
{
    // 1. 检查用户名和邮箱是否存在
    if (m_userRepository.usernameExists(username))
    {
        return RegisterResult::UsernameExists;
    }
    if (m_userRepository.emailExists(email))
    {
        return RegisterResult::EmailExists;
    }
    std::cout << "begin encryptedPassword" << std::endl;
    // 2. 密码加密
    std::string salt = generateSalt();
    std::string encryptedPassword = hashPasswordWithSalt(password, salt);
    // 3. 写入数据库
    const auto userId =
        m_userRepository.createUser(username, encryptedPassword, email, nickname, salt);
    if (userId == 0)
    {
        // 插入失败
        return RegisterResult::DatabaseError;
    }

    // 这时候用户数据已经插入数据库中,现在初始化仓库
    Json::Value json;
    json["userid"] = userId;
    json["width"] = INVENTORY_WIDTH;
    json["height"] = INVENTORY_HEIGHT;

    // JSON 对象序列化为字符串
    Json::StreamWriterBuilder builder;
    const std::string message = Json::writeString(builder, json);
    auto* plugin = drogon::app().getPlugin<AuthPlugin>();
    const bool accept = plugin->publish("user.event", "user.initInventory", message);
    if (!accept)
    {
        // 消息未被客户端接受，需要记录日志或采取补偿措施
        std::cout << "init inventory failed" << std::endl;
    }
    return RegisterResult::Success;
}

LoginResult AuthService::loginUser(const std::string& username, const std::string& password,
                                   std::string& token)
{
    std::cout << "==========LoginUser========" << std::endl;
    // 检查用户是否存在
    if (!m_userRepository.usernameExists(username))
    {
        std::cout << "UserNotFound" << std::endl;
        return LoginResult::UserNotFound;
    }
    std::cout << "verifyPassword" << std::endl;
    // 检测密码是否正确
    if (!m_userRepository.verifyPassword(username, password))
    {
        std::cout << "登录失败" << std::endl;
        return LoginResult::InvalidPassword;
    }
    std::cout << "verifyPassword done" << std::endl;
    // 根据用户id生成token
    // 注意：getUserIdByUsername 返回 false 时 userid 仍是 0，
    // 这里必须提前 return，否则会签发一个 sub=0 的 token
    uint64_t userid = 0;
    if (!m_userRepository.getUserIdByUsername(username, userid) || userid == 0)
    {
        return LoginResult::DatabaseError;
    }
    token = JwtHandler::generateToken(userid);
    return LoginResult::Success;
}

void AuthService::logoutUser(const std::string& token, std::function<void(LogoutResult)>&& callback)
{
    JwtClaims claims;

    // 1 验证jwt
    try
    {
        claims = JwtHandler::verify(token);
    }
    catch (const std::exception& e)
    {
        LOG_WARN << "Invalid JWT in logout request: " << e.what();
        callback(LogoutResult::InvalidToken);
        return;
    }

    // 2. 获取 AuthPlugin
    auto* plugin = drogon::app().getPlugin<AuthPlugin>();

    if (!plugin)
    {
        LOG_ERROR << "AuthPlugin is unavailable";
        callback(LogoutResult::RedisError);
        return;
    }

    // 3. 获取 TokenBlackList

    auto blacklist = plugin->getTokenBlacklist();
    if (!blacklist)
    {
        LOG_ERROR << "TokenBlackList is unavailable";
        callback(LogoutResult::RedisError);
        return;
    }
    // 4. 将 token 添加到 Redis 的黑名单中

    blacklist->revoke(claims.jti, claims.expiresAt,
                      [callback = std::move(callback)](RevokeStatus status) mutable
                      {
                          switch (status)
                          {
                          case RevokeStatus::Success:
                              callback(LogoutResult::Success);
                              break;
                          case RevokeStatus::InvalidJti:
                          case RevokeStatus::InvalidExpiration:
                              callback(LogoutResult::InvalidToken);
                              break;

                          case RevokeStatus::Error:
                              callback(LogoutResult::RedisError);
                              break;
                          }
                      });
}