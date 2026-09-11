#ifndef USER_REPOSITORY_H_
#define USER_REPOSITORY_H_

#include <drogon/drogon.h>
#include <drogon/orm/DbClient.h>
#include <memory>
class AuthRepository
{
  public:
    typedef std::shared_ptr<AuthRepository> ptr;
    explicit AuthRepository(const drogon::orm::DbClientPtr& dbclient);

    // 查找用户是否存在
    bool usernameExists(const std::string& username);
    // 查找邮箱是否存在
    bool emailExists(const std::string& email);
    // 创建用户
    bool createUser(const std::string& username, const std::string& passwordHash,
                    const std::string& email, const std::string nickname);

  private:
    drogon::orm::DbClientPtr m_dbclient;
};
#endif