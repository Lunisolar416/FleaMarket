#ifndef AUTH_REPOSITORY_H_
#define AUTH_REPOSITORY_H_

#include <drogon/drogon.h>
#include <drogon/orm/DbClient.h>
#include <memory>
class AuthRepository
{
  public:
    explicit AuthRepository(const drogon::orm::DbClientPtr& dbclient);

    bool usernameExists(const std::string& name);
    bool emailExists(const std::string& email);

    uint64_t createUser(const std::string& username, const std::string& passwordHash,
                        const std::string& email, const std::string nickname,
                        const std::string& salt);

    // 按用户名取出 salt 和 password_hash，供 Service 层校验密码
    bool verifyPassword(const std::string& username, const std::string& password);

    // 按用户名取 userId，登录成功后签发 token 用
    bool getUserIdByUsername(const std::string& username, uint64_t& userId);

  private:
    drogon::orm::DbClientPtr m_dbclient;
};
#endif