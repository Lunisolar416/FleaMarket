#ifndef USER_SERVICE_H_
#define USER_SERVICE_H_
#include "../include/UserRepository.h"
#include <string>

enum class RegisterResult
{
    Success,
    UsernameExists,
    EmailExists,
    InvalidUsername,
    InvalidEmail,
    InvalidPassword,
    DatabaseError
};

enum class LoginResult
{
    Success,
    InvalidCredentials,
    UserNotFound,
    DatabaseError
};

class UserService
{
  public:
    typedef std::shared_ptr<UserService> ptr;
    const char* getRegisterMessage(RegisterResult result);
    RegisterResult registerUser(const std::string& username, const std::string& email,
                                const std::string& password);
    const char* getLoginMessage(LoginResult result);
    LoginResult loginUser(const std::string& username, const std::string& password);

  private:
    UserRepository m_userRepository;
};

#endif