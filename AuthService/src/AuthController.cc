#include "../include/AuthController.h"
#include "../include/AuthService.h"
#include <drogon/HttpResponse.h>
#include <drogon/HttpTypes.h>
#include <json/value.h>

/*
void AuthController::registerRoutes()
{
    drogon::app().registerHandler("/api/register", &AuthController::handleRegister,
{drogon::Post}, "register_api"); drogon::app().registerHandler("/api/login",
&AuthController::handlelogin, {drogon::Post}, "login_api");
}*/

void AuthController::handleRegister(const drogon::HttpRequestPtr& req,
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
    // 不打印请求体：里面有明文密码
    LOG_INFO << "register request: username=" << (*json)["username"].asString();
    // 检查是否合法
    if (!json->isMember("username") || !json->isMember("email") || !json->isMember("password") ||
        !json->isMember("nickname"))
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
    auto nickname = (*json)["nickname"].asString();
    // 检测是否为空
    if (username.empty() || email.empty() || password.empty() || nickname.empty())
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

    RegisterResult regisgerResult = m_userService.registerUser(username, email, password, nickname);

    Json::Value result;
    result["result"] = regisgerResult == RegisterResult::Success ? "success" : "error";
    result["message"] = m_userService.getRegisterMessage(regisgerResult);
    auto resp = drogon::HttpResponse::newHttpJsonResponse(result);
    if (regisgerResult == RegisterResult::Success)
    {
        resp->setStatusCode(drogon::k200OK);
    }
    else
    {
        resp->setStatusCode(drogon::k400BadRequest);
    }
    callback(resp);
}
void AuthController::handlelogin(const drogon::HttpRequestPtr& req,
                                 std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{

    // 用户登录就携带了账号(username)和密码
    auto json = req->getJsonObject();
    // 合法性检查
    if (!json)
    {
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::HttpStatusCode::k400BadRequest);
        resp->setBody("Invalid JSON");
        callback(resp);
        return;
    }
    // 不打印请求体：里面有明文密码
    LOG_INFO << "login request received";
    // 检测是否为空
    auto username = (*json)["username"].asString();
    auto password = (*json)["password"].asString();
    std::string token = "";
    // 登录
    LoginResult loginResult = m_userService.loginUser(username, password, token);
    // 不打印 token：日志泄露等于凭证泄露

    Json::Value result;
    result["result"] = loginResult == LoginResult::Success ? "success" : "error";
    result["message"] = m_userService.getLoginMessage(loginResult);

    drogon::HttpStatusCode code;
    if (loginResult == LoginResult::Success)
    {
        result["token"] = token;
        code = drogon::k200OK;
    }
    else
    {
        code = drogon::k400BadRequest;
    }
    auto resp = drogon::HttpResponse::newHttpJsonResponse(result);
    resp->setStatusCode(code);
    callback(resp);
}

void AuthController::handlelogout(const drogon::HttpRequestPtr& req,
                                  std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{
    auto json = req->getJsonObject();
    if (!json || !json->isMember("token"))
    {
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::HttpStatusCode::k400BadRequest);
        resp->setBody("Invalid JSON or missing token");
        callback(resp);
        return;
    }

    std::string token = (*json)["token"].asString();
}