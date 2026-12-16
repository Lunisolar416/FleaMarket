#include "../include/UserRepository.h"
#include "../../models/Users.h"
#include "../../util/hash.h"
#include "../include/UserService.h"
#include <drogon/orm/Criteria.h>
#include <drogon/orm/DbClient.h>
#include <drogon/orm/Exception.h>
#include <drogon/orm/Mapper.h>
#include <optional>
UserRepository::UserRepository(const drogon::orm::DbClientPtr& dbclient) : m_dbclient(dbclient) {}

std::optional<UserProfile> UserRepository::getUserById(int userId)
{
    // 查询数据库，获取用户信息
    // 如果用户存在，返回UserProfile对象，否则返回std::nullopt

    try
    {
        drogon::orm::Mapper<drogon_model::flea_market::Users> mapper(m_dbclient);
        auto user = mapper.findByPrimaryKey(userId);
        UserProfile userProfile;
        userProfile.nickname = user.getValueOfNickname();
        userProfile.email = user.getValueOfEmail();
        userProfile.level = user.getValueOfLevel();
        userProfile.roubles = 1;
        return userProfile;
    }
    catch (const drogon::orm::DrogonDbException& e)
    {
        throw;
    }
}
bool UserRepository::usernameExists(uint64_t excludeUserId, const std::string& name)
{
    try
    {
        drogon::orm::Mapper<drogon_model::flea_market::Users> mapper(m_dbclient);
        // 查询数据库，检查用户名是否存在，排除指定的用户ID
        auto users = mapper.findBy(
            drogon::orm::Criteria("username", drogon::orm::CompareOperator::EQ, name) &&
            drogon::orm::Criteria("id", drogon::orm::CompareOperator::NE, excludeUserId));
        return !users.empty();
    }
    catch (const drogon::orm::DrogonDbException& e)
    {
        throw;
    }
}
bool UserRepository::updateUserInfo(const uint64_t userId, const std::string& username,
                                    const std::string& nickname)
{
    drogon::orm::Mapper<drogon_model::flea_market::Users> mapper(m_dbclient);

    try
    {
        // 根据用户 ID 查询记录。
        // 如果用户不存在，findByPrimaryKey() 会抛出 ORM 异常。
        auto user = mapper.findByPrimaryKey(userId);

        // 修改 ORM 对象中的字段。
        user.setUsername(username);
        user.setNickname(nickname);

        // 将修改写入数据库。
        mapper.update(user);
        return true;
    }
    catch (const drogon::orm::DrogonDbException&)
    {
        throw;
    }
}

bool UserRepository::checkOldPassword(uint64_t userId, const std::string& password)
{
    try
    {
        // 先根据用户id找出该用户对应的salt
        drogon::orm::Mapper<drogon_model::flea_market::Users> mapper(m_dbclient);
        auto user = mapper.findByPrimaryKey(userId);
        const std::string& salt = user.getValueOfSalt();
        const std::string& db_password = user.getValueOfPasswordHash();

        std::string encrypted_password = hashPasswordWithSalt(password, salt);

        // 比较结果
        return encrypted_password == db_password;
    }
    catch (const drogon::orm::DrogonDbException& e)
    {
        LOG_ERROR << "Failed to query user while checking old password: " << e.base().what();

        // 向上层传递数据库异常，由上层决定如何处理
        throw;
    }
}
bool UserRepository::updatePassword(uint64_t userId, const std::string& password,
                                    const std::string& salt)
{
    try
    {
        drogon::orm::Mapper<drogon_model::flea_market::Users> mapper(m_dbclient);
        auto user = mapper.findByPrimaryKey(userId);

        // update salt and password;
        user.setPasswordHash(password);
        user.setSalt(salt);
        mapper.update(user);

        return true;
    }
    catch (const drogon::orm::DrogonDbException& e)
    {
        LOG_ERROR << "Failed to query user while update new password: " << e.base().what();
        throw;
    }
}