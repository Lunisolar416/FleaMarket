#include "../include/UserController.h"
#include "../include/UserService.h"
#include <drogon/HttpResponse.h>
void UserController::registerRoutes()
{
    drogon::app().registerHandler("/api/register", &UserController::handleRegister, {drogon::Post},
                                  "register_api");
    drogon::app().registerHandler("/api/login", &UserController::handlelogin, {drogon::Post},
                                  "login_api");
}

void UserController::handleRegister(const drogon::HttpRequestPtr& req,
                                    std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{

    auto json = req->getJsonObject();
    if (!json)
    {
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::HttpStatusCode::k400BadRequest);
        resp->setBody("Invalid JSON");
        callback(resp);
        return;
    }
    std::cout << "Received registration request: " << json->toStyledString() << std::endl;
    // 检查是否合法
    if (!json->isMember("username") || !json->isMember("email") || !json->isMember("password"))
    {
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::HttpStatusCode::k400BadRequest);
        resp->setBody("Missing required fields");
        callback(resp);
        return;
    }
    auto username = (*json)["username"].asString();
    auto email = (*json)["email"].asString();
    auto password = (*json)["password"].asString();
    // 检测是否为空
    if (username.empty() || email.empty() || password.empty())
    {
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::HttpStatusCode::k400BadRequest);
        resp->setBody("Username, email, and password cannot be empty");
        callback(resp);
        return;
    }
    /*
    std::cout << "Username: " << username << std::endl;
    std::cout << "Email: " << email << std::endl;
    std::cout << "Password: " << password << std::endl;*/

    RegisterResult regisgerResult = m_userService.registerUser(username, email, password);

    Json::Value result;
    result["result"] = regisgerResult == RegisterResult::Success ? "success" : "error";
    result["message"] = m_userService.getRegisterMessage(regisgerResult);
    auto resp = drogon::HttpResponse::newHttpJsonResponse(result);
    callback(resp);
}
void UserController::handlelogin(const drogon::HttpRequestPtr& req,
                                 std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{
}
