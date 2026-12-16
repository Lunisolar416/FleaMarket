#include "../include/AuthRepository.h"
#include "../../models/Users.h"
#include "../../util/hash.h"
#include <drogon/orm/Criteria.h>
#include <drogon/orm/DbClient.h>
#include <drogon/orm/Exception.h>
#include <drogon/orm/Mapper.h>
#include <iostream>
AuthRepository::AuthRepository(const drogon::orm::DbClientPtr& dbclient) : m_dbclient(dbclient)
{
    std::cout << "AuthRepository constructor: " << m_dbclient.get() << std::endl;
}

bool AuthRepository::usernameExists(const std::string& name)
{
    try
    {
        drogon::orm::Mapper<drogon_model::flea_market::Users> mapper(m_dbclient);

        auto users =
            mapper.findBy(drogon::orm::Criteria(drogon_model::flea_market::Users::Cols::_username,
                                                drogon::orm::CompareOperator::EQ, name));

        return !users.empty();
    }
    catch (const drogon::orm::DrogonDbException& e)
    {
        std::cout << "usernameExists error: " << e.base().what() << std::endl;
        return false;
    }
}

bool AuthRepository::emailExists(const std::string& email)
{
    try
    {
        drogon::orm::Mapper<drogon_model::flea_market::Users> mapper(m_dbclient);

        auto emails =
            mapper.findBy(drogon::orm::Criteria(drogon_model::flea_market::Users::Cols::_email,
                                                drogon::orm::CompareOperator::EQ, email));

        return !emails.empty();
    }
    catch (const drogon::orm::DrogonDbException& e)
    {
        std::cout << "emailExists error: " << e.base().what() << std::endl;
        return false;
    }
}

uint64_t AuthRepository::createUser(const std::string& username, const std::string& passwordHash,
                                    const std::string& email, const std::string nickname,
                                    const std::string& salt)
{
    try
    {
        drogon_model::flea_market::Users user;
        user.setUsername(username);
        user.setPasswordHash(passwordHash);
        user.setEmail(email);
        user.setNickname(nickname);
        user.setSalt(salt);

        drogon::orm::Mapper<drogon_model::flea_market::Users> mapper(m_dbclient);
        mapper.insert(user);

        return static_cast<uint64_t>(user.getValueOfId());
    }
    catch (const drogon::orm::DrogonDbException& e)
    {
        std::cout << "createUser error: " << e.base().what() << std::endl;
        return 0;
    }
}

bool AuthRepository::verifyPassword(const std::string& username, const std::string& password)
{
    try
    {
        drogon::orm::Mapper<drogon_model::flea_market::Users> mapper(m_dbclient);
        auto user =
            mapper.findOne(drogon::orm::Criteria(drogon_model::flea_market::Users::Cols::_username,
                                                 drogon::orm::CompareOperator::EQ, username));
        // 找到盐值,将password在加密
        auto saltPtr = user.getSalt();
        auto hashPtr = user.getPasswordHash();
        if (!saltPtr || !hashPtr)
        {
            std::cout << "salt or hash is null" << std::endl;
            return false;
        }
        std::string salt = *saltPtr;
        std::string encryptedPassword_in_db = *hashPtr;
        std::cout << "salt :" << salt << std::endl;
        std::cout << "encryptedPassword_in_db :" << encryptedPassword_in_db << std::endl;
        // 和数据库中的passwordHash对比，如果一致则成功
        if (encryptedPassword_in_db != hashPasswordWithSalt(password, salt))
        {
            std::cout << "密码不一致" << std::endl;
            return false;
        }
        return true;
    }
    catch (const drogon::orm::UnexpectedRows& u)
    {
        std::cout << "user does't exist" << u.what() << std::endl;
        return false;
    }
    catch (const drogon::orm::DrogonDbException& e)
    {
        std::cout << "getSaltAndHash error: " << e.base().what() << std::endl;
        return false;
    }
}

bool AuthRepository::getUserIdByUsername(const std::string& username, uint64_t& userId)
{
    try
    {
        drogon::orm::Mapper<drogon_model::flea_market::Users> mapper(m_dbclient);

        auto users =
            mapper.findBy(drogon::orm::Criteria(drogon_model::flea_market::Users::Cols::_username,
                                                drogon::orm::CompareOperator::EQ, username));

        if (users.empty())
        {
            return false;
        }

        userId = static_cast<uint64_t>(users[0].getValueOfId());
        return true;
    }
    catch (const drogon::orm::DrogonDbException& e)
    {
        std::cout << "getUserIdByUsername error: " << e.base().what() << std::endl;
        return false;
    }
}