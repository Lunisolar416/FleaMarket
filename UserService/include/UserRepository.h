#ifndef USER_REPOSITORY_H_
#define USER_REPOSITORY_H_

#include "User.h"
#include <memory>
class UserRepository
{
  public:
    typedef std::shared_ptr<UserRepository> ptr;
    bool saveUser(const User::ptr& user);

    bool isUsernameExists(const std::string& username);
    bool isEmailExists(const std::string& email);

  private:
};
#endif