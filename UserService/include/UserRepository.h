#ifndef USER_REPOSITORY_H_
#define USER_REPOSITORY_H_

#include "../../models/Users.h"
#include <drogon/drogon.h>
#include <drogon/orm/DbClient.h>
#include <memory>
#include <optional>
class UserProfile;
class UserRepository
{
  public:
    explicit UserRepository(const drogon::orm::DbClientPtr& dbclient);

    // 更新用户信息
    std::optional<UserProfile> getUserById(int userId);
    bool usernameExists(uint64_t excludeUserId, const std::string& name);
    bool updateUserInfo(const uint64_t userId, const std::string& username,
                        const std::string& nickname);

    // 更新密码
    bool checkOldPassword(uint64_t userId, const std::string& password);
    bool updatePassword(uint64_t userId, const std::string& password, const std::string& salt);

  private:
    drogon::orm::DbClientPtr m_dbclient;
};

#endif // USER_REPOSITORY_H_