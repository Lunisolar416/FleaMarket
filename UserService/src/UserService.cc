#include "../include/UserService.h"
#include "../../util/hash.h"
#include <drogon/orm/Exception.h>

UserService::UserService(const drogon::orm::DbClientPtr& dbclient) : m_userRepository(dbclient) {}

const char* UserService::getUpdateUserInfoMessage(UpdateUserInfoResult result)
{
    switch (result)
    {
    case UpdateUserInfoResult::Success:
        return "User info updated successfully";
    case UpdateUserInfoResult::UserNotFound:
        return "User not found";
    case UpdateUserInfoResult::UsernameAlreadyExists:
        return "Username already exists";
    case UpdateUserInfoResult::DatabaseError:
        return "Database error";
    default:
        return "Unknown error";
    }
}

std::optional<UserProfile> UserService::getUserById(int userId)
{
    return m_userRepository.getUserById(userId);
}

UpdateUserInfoResult UserService::updateUserInfo(uint64_t userId, const std::string& username,
                                                 const std::string& nickname)
{
    try
    {
        if (m_userRepository.usernameExists(userId, username))
        {
            LOG_WARN << "UserService::updateUserInfo: Username already exists";
            return UpdateUserInfoResult::UsernameAlreadyExists;
        }
        const bool success = m_userRepository.updateUserInfo(userId, username, nickname);

        return success ? UpdateUserInfoResult::Success : UpdateUserInfoResult::UserNotFound;
    }
    catch (const drogon::orm::DrogonDbException& e)
    {
        LOG_ERROR << "UserService::updateUserInfo: Update user info failed: " << e.base().what();
        return UpdateUserInfoResult::DatabaseError;
    }
}

bool UserService::checkOldPassword(uint64_t userId, const std::string& password)
{
    try
    {
        return m_userRepository.checkOldPassword(userId, password);
    }
    catch (const drogon::orm::DrogonDbException& e)
    {
        LOG_ERROR << "Failed to check old password: " << e.base().what();
        return false;
    }
}

bool UserService::updatePassword(uint64_t userId, const std::string& password)
{
    try
    {
        const std::string salt = generateSalt();

        const std::string passwordHash = hashPasswordWithSalt(password, salt);

        return m_userRepository.updatePassword(userId, passwordHash, salt);
    }
    catch (const drogon::orm::DrogonDbException& e)
    {
        LOG_ERROR << "Failed to update password: " << e.base().what();

        throw;
    }
}
