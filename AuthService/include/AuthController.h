#ifndef AUTH_CONTROLLER_H_
#define AUTH_CONTROLLER_H_
#include "../include/AuthService.h"
#include <drogon/HttpController.h>
#include <drogon/HttpTypes.h>
#include <drogon/drogon.h>
#include <memory>
class AuthController : public drogon::HttpController<AuthController>
{
    typedef std::shared_ptr<AuthController> ptr;

  public:
    AuthController() : m_userService(drogon::app().getDbClient()) {}
    // static void registerRoutes();
    METHOD_LIST_BEGIN;

    ADD_METHOD_TO(AuthController::handleRegister, "/api/register", drogon::Post);
    ADD_METHOD_TO(AuthController::handlelogin, "/api/login", drogon::Post);
    ADD_METHOD_TO(AuthController::handlelogout, "/api/logout", drogon::Post);
    METHOD_LIST_END;

  private:
    void handleRegister(const drogon::HttpRequestPtr& req,
                        std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    void handlelogin(const drogon::HttpRequestPtr& req,
                     std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void handlelogout(const drogon::HttpRequestPtr& req,
                      std::function<void(const drogon::HttpResponsePtr&)>&& callback);

  private:
    AuthService m_userService;
};

#endif