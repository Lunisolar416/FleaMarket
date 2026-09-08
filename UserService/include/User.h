#ifndef USER_H_
#define USER_H_
#include <cstdint>
#include <memory>
#include <string>
class User
{
  public:
    typedef std::shared_ptr<User> ptr;
    User(std::string username, std::string email, std::string passwordHash)
        : m_id(0), m_username(username), m_email(email), m_passwordHash(passwordHash)
    {
        // 使用雪花算法生成id
    }

  private:
    uint64_t m_id;
    std::string m_username;
    std::string m_email;
    std::string m_passwordHash;
};

#endif