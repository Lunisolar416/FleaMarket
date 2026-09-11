#include "../include/GatewayController.h"
void GatewayController::registerGateway(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{
    std::cout << "========== registerGateway called ==========" << std::endl;
    auto resp = drogon::HttpResponse::newHttpResponse();
    drogon::app().forward(req, std::move(callback), "http://127.0.0.1:9001");
}
void GatewayController::loginGateway(const drogon::HttpRequestPtr& req,
                                     std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{
    std::cout << "========== loginGateway called ==========" << std::endl;
    drogon::app().forward(req, std::move(callback), "http://127.0.0.1:9001");
}

void GatewayController::checkToken(const drogon::HttpRequestPtr& req,
                                   std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{
    drogon::app().forward(req, std::move(callback), "http://127.0.0.1:9001");
}
