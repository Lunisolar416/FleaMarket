#include "../include/UserService.h"
#include "User.h"

const char* UserService::getRegisterMessage(RegisterResult result)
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

RegisterResult UserService::registerUser(const std::string& username, const std::string& email,
                                         const std::string& password)
{
    // 检查用户名是否已经存在
    // 检查用户名是否在黑名单中
    // 检查邮箱是否存在

    // 检查密码是否合法
}