#ifndef USER_CONTROLLER_H_
#define USER_CONTROLLER_H_
#include "../include/UserService.h"
#include <drogon/HttpController.h>
#include <drogon/HttpTypes.h>
#include <drogon/drogon.h>
#include <memory>

class UserController : public drogon::HttpController<UserController>
{
  public:
    typedef std::shared_ptr<UserController> ptr;

    UserController() : m_userService(drogon::app().getDbClient()) {}
    METHOD_LIST_BEGIN;

    ADD_METHOD_TO(UserController::handleGetUserInfo, "/api/user/profile", drogon::Get);
    ADD_METHOD_TO(UserController::handleUpdateUserInfo, "/api/user/profile", drogon::Patch);
    ADD_METHOD_TO(UserController::handleChangeUserPassword, "/api/user/change-password",
                  drogon::Post);

    METHOD_LIST_END;

  private:
    void handleGetUserInfo(const drogon::HttpRequestPtr& req,
                           std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void handleUpdateUserInfo(const drogon::HttpRequestPtr& req,
                              std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void handleChangeUserPassword(const drogon::HttpRequestPtr& req,
                                  std::function<void(const drogon::HttpResponsePtr&)>&& callback);

  private:
    UserService m_userService;
};

#endif // USER_CONTROLLER_H_