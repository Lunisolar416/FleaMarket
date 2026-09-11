#include "../include/AuthRepository.h"
#include "../../models/Users.h"
#include <drogon/orm/Criteria.h>
#include <drogon/orm/DbClient.h>
#include <drogon/orm/Exception.h>
#include <drogon/orm/Mapper.h>
AuthRepository::AuthRepository(const drogon::orm::DbClientPtr& dbclient) : m_dbclient(dbclient)
{
    std::cout << "AuthRepository constructor: " << m_dbclient.get() << std::endl;
}

bool AuthRepository::usernameExists(const std::string& name)
{

    drogon::orm::Mapper<drogon_model::flea_market::Users> mapper(m_dbclient);

    auto users = mapper.findBy(drogon::orm::Criteria(
        drogon_model::flea_market::Users::Cols::_username, drogon::orm::CompareOperator::EQ, name));
    return !users.empty();
}

bool AuthRepository::emailExists(const std::string& email)
{
    std::cout << "emailExists" << std::endl;
    drogon::orm::Mapper<drogon_model::flea_market::Users> mapper(m_dbclient);

    auto emails = mapper.findBy(drogon::orm::Criteria(
        drogon_model::flea_market::Users::Cols::_email, drogon::orm::CompareOperator::EQ, email));

    return !emails.empty();
}

bool AuthRepository::createUser(const std::string& username, const std::string& passwordHash,
                                const std::string& email, const std::string nickname)
{
    try
    {
        drogon_model::flea_market::Users user;
        user.setUsername(username);
        user.setPasswordHash(passwordHash);
        user.setEmail(email);
        user.setNickname(nickname);

        drogon::orm::Mapper<drogon_model::flea_market::Users> mapper(m_dbclient);
        mapper.insert(user);
        return true;
    }
    catch (drogon::orm::DrogonDbException& e)
    {
        std::cout << "createAuthError" << e.base().what() << std::endl;
        return false;
    }
}