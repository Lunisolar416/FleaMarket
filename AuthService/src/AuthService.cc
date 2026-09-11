#include "../include/AuthService.h"
#include "../../util/hash.h"

AuthService::AuthService(const drogon::orm::DbClientPtr& dbclient) : m_userRepository(dbclient) {}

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
        return "v login successfully";
    case LoginResult::UserNotFound:
        return "user does't exist,please register first";
    case LoginResult::DatabaseError:
        return "login failed";
    case LoginResult::InvalidCredentials:
        return "Credentials error";
    default:
        return "unkown error";
    }
}
RegisterResult AuthService::registerUser(const std::string& username, const std::string& email,
                                         const std::string& password, const std::string& nickname)
{
    std::cout << "AuthService RegisterAuth" << std::endl;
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
    std::cout << "salt: " << salt << std::endl;
    std::string encryptedPassword = hashPasswordWithSalt(password, salt);
    std::cout << "encryptedPassword: " << encryptedPassword << std::endl;
    // 3. 写入数据库

    if (!m_userRepository.createUser(username, password, email, nickname))
    {
        // 插入失败
        return RegisterResult::DatabaseError;
    }

    return RegisterResult::Success;
}

LoginResult AuthService::loginUser(const std::string& name, const std::string& password)
{
    // 检查用户是否存在
    if (!m_userRepository.usernameExists(name))
    {
        std::cout << "UserNotFound" << std::endl;
        return LoginResult::UserNotFound;
    }
    // 检测密码是否正确

    // 生成token,将其放入redis中
}