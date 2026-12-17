#ifndef AUTH_SERVICE_H_
#define AUTH_SERVICE_H_
#include "../include/AuthRepository.h"
#include <drogon/orm/DbClient.h>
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
    InvalidPassword,
    InvalidCredentials,
    UserNotFound,
    DatabaseError
};

enum class LogoutResult
{
    Success,
    InvalidToken,
    RedisError
};
class AuthService
{
  public:
    typedef std::shared_ptr<AuthService> ptr;

    explicit AuthService(const drogon::orm::DbClientPtr& dbclient);
    ~AuthService();
    const char* getRegisterMessage(RegisterResult result);
    RegisterResult registerUser(const std::string& username, const std::string& email,
                                const std::string& password, const std::string& nickname);
    const char* getLoginMessage(LoginResult result);
    LoginResult loginUser(const std::string& username, const std::string& password,
                          std::string& token);

    void logoutUser(const std::string& token, std::function<void(LogoutResult)>&& callback);

  private:
    AuthRepository m_userRepository;
};

#endif