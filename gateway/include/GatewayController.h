#ifndef GATEWAY_CONTROLLER_H
#define GATEWAY_CONTROLLER_H
#include "../../util/TokenBlacklist/TokenBlacklist.h"
#include <drogon/HttpController.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <drogon/HttpTypes.h>
#include <drogon/drogon.h>
#include <drogon/nosql/RedisClient.h>

class GatewayPlugin : public drogon::Plugin<GatewayPlugin>
{

  public:
    void initAndStart(const Json::Value& config) override;

    void shutdown() override;

    std::shared_ptr<drogon::nosql::RedisClient> getRedisClient() const
    {
        return m_redisClient;
    }
    std::shared_ptr<TokenBlackList> getTokenBlacklist() const
    {
        return m_tokenBlacklist;
    }

  private:
    std::shared_ptr<drogon::nosql::RedisClient> m_redisClient;
    std::shared_ptr<TokenBlackList> m_tokenBlacklist;
};

class AuthFilter : public drogon::HttpFilter<AuthFilter>
{
  public:
    void doFilter(const drogon::HttpRequestPtr& req, drogon::FilterCallback&& fcb,
                  drogon::FilterChainCallback&& fccb) override;
};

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

    // Auth
    ADD_METHOD_TO(GatewayController::registerGateway, "/api/register", drogon::Post);
    ADD_METHOD_TO(GatewayController::loginGateway, "/api/login", drogon::Post);
    /*
    被authfilter取代
    ADD_METHOD_TO(GatewayController::checkToken, "/api/check_token", drogon::Get);*/
    ADD_METHOD_TO(GatewayController::logout, "/api/logout", drogon::Post);

    // user
    ADD_METHOD_TO(GatewayController::getUserInfo, "/api/user/profile", drogon::Get, "AuthFilter");
    ADD_METHOD_TO(GatewayController::updateUserInfo, "/api/user/profile", drogon::Patch,
                  "AuthFilter");
    ADD_METHOD_TO(GatewayController::changeUserPassword, "/api/user/change-password", drogon::Post,
                  "AuthFilter");

    // inventory
    ADD_METHOD_TO(GatewayController::getInventory, "/api/inventory", drogon::Get, "AuthFilter");
    // market

    METHOD_LIST_END;

  private:
    // AUTH
    void registerGateway(const drogon::HttpRequestPtr& req,
                         std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void loginGateway(const drogon::HttpRequestPtr& req,
                      std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    /*void checkToken(const drogon::HttpRequestPtr& req,
                    std::function<void(const drogon::HttpResponsePtr&)>&& callback);*/
    void logout(const drogon::HttpRequestPtr& req,
                std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    // USER
    void getUserInfo(const drogon::HttpRequestPtr& req,
                     std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void updateUserInfo(const drogon::HttpRequestPtr& req,
                        std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void changeUserPassword(const drogon::HttpRequestPtr& req,
                            std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    // INVENTORY
    void getInventory(const drogon::HttpRequestPtr& req,
                      std::function<void(const drogon::HttpResponsePtr&)>&& callback);
};

#endif