#ifndef USER_CONTROLLER_H_
#define USER_CONTROLLER_H_
#include "../include/UserService.h"
#include <drogon/drogon.h>
#include <memory>
class UserController
{
    typedef std::shared_ptr<UserController> ptr;

  public:
    static void registerRoutes();

  private:
    void handleRegister(const drogon::HttpRequestPtr& req,
                        std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    void handlelogin(const drogon::HttpRequestPtr& req,
                     std::function<void(const drogon::HttpResponsePtr&)>&& callback);

  private:
    UserService m_userService;
};

#endif