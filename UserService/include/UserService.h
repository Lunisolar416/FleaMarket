#ifndef USER_SERVICE_H_
#define USER_SERVICE_H_
#include "UserRepository.h"
#include <cstdint>
#include <drogon/orm/DbClient.h>
#include <memory>
#include <string>

struct UserProfile
{
    std::string nickname;
    std::string email;
    int level = 1;
    int64_t roubles = 0;
};

enum class UpdateUserInfoResult
{
    Success,
    UserNotFound,
    UsernameAlreadyExists,
    DatabaseError
};

class UserService
{
  public:
    typedef std::shared_ptr<UserService> ptr;
    explicit UserService(const drogon::orm::DbClientPtr& dbclient);

    std::optional<UserProfile> getUserById(int userId);

    // 修改用户信息
    const char* getUpdateUserInfoMessage(UpdateUserInfoResult result);
    UpdateUserInfoResult updateUserInfo(const uint64_t userId, const std::string& username,
                                        const std::string& nickname);
    // 修改密码

    bool checkOldPassword(uint64_t userId, const std::string& password);
    bool updatePassword(uint64_t userId, const std::string& password);

  private:
    UserRepository m_userRepository;
};

#endif