#ifndef GATEWAY_CONTROLLER_H
#define GATEWAY_CONTROLLER_H
#include <drogon/HttpController.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <drogon/HttpTypes.h>
#include <drogon/drogon.h>

class GatewayController : public drogon::HttpController<GatewayController>
{
  public:
    /*
    static void registerRoutes()
    {

        drogon::app().registerHandler(
            "/api/register",
            [](const drogon::HttpRequestPtr& req,
               std::function<void(const drogon::HttpResponsePtr&)>&& callback)
            {
                auto resp = drogon::HttpResponse::newHttpResponse();
                auto userServiceHost =
                    drogon::app().getCustomConfig()["user_service"]["host"].asString();
                std::cout << "User Service Host: " << userServiceHost << std::endl;
                drogon::app().forward(req, std::move(callback), "http://127.0.0.1:9001");
            },
            {drogon::Post}, "register_api");
        drogon::app().registerHandler(
            "/api/login",
            [](const drogon::HttpRequestPtr& req,
               std::function<void(const drogon::HttpResponsePtr&)>&& callback)
            { drogon::app().forward(req, std::move(callback), "http://127.0.0.1:9001"); },
            {drogon::Post}, "login_api");
    };取消手动注册路由*/
    METHOD_LIST_BEGIN;

    // 用户相关
    ADD_METHOD_TO(GatewayController::registerGateway, "/api/register", drogon::Post);
    ADD_METHOD_TO(GatewayController::loginGateway, "/api/login", drogon::Post);
    ADD_METHOD_TO(GatewayController::checkToken, "/api/check_token", drogon::Get);
    ADD_METHOD_TO(GatewayController::logout, "/api/logout", drogon::Post);

    METHOD_LIST_END;

  private:
    void registerGateway(const drogon::HttpRequestPtr& req,
                         std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void loginGateway(const drogon::HttpRequestPtr& req,
                      std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void checkToken(const drogon::HttpRequestPtr& req,
                    std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void logout(const drogon::HttpRequestPtr& req,
                std::function<void(const drogon::HttpResponsePtr&)>&& callback);
};

#endif