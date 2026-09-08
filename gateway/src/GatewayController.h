#ifndef GATEWAY_CONTROLLER_H
#define GATEWAY_CONTROLLER_H
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <drogon/HttpTypes.h>
#include <drogon/drogon.h>

class GatewayController
{
  public:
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
    };
};

#endif