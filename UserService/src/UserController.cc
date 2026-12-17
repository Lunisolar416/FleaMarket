#include "../include/UserController.h"
#include "../../util/AuthUtils.h"
#include "../../util/JwtHandle.h"
#include <cstddef>
#include <cstdint>
#include <drogon/HttpResponse.h>
#include <drogon/HttpTypes.h>
#include <drogon/drogon.h>
#include <iostream>
#include <json/value.h>
#include <optional>
#include <trantor/utils/Logger.h>

void UserController::handleGetUserInfo(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{
    // 1. 提取 Token
    /*
    const auto tokenOpt = AuthUtils::extractToken(req);

    if (!tokenOpt.has_value())
    {
        Json::Value json;
        json["success"] = false;
        json["message"] = "Missing or invalid Authorization header";

        auto response = drogon::HttpResponse::newHttpJsonResponse(json);
        response->setStatusCode(drogon::k401Unauthorized);
        callback(response);
        return;
    }
*/
    // 2. 验证 Token 并获取用户 ID

    const auto userIdHeader = req->getHeader("X-User-Id");
    LOG_INFO << "[UserService] X-User-Id: " << (userIdHeader.empty() ? "<EMPTY>" : userIdHeader);
    if (userIdHeader.empty())
    {
        Json::Value json;
        json["success"] = false;
        json["message"] = "Missing internal user identity";

        auto response = drogon::HttpResponse::newHttpJsonResponse(json);
        response->setStatusCode(drogon::k401Unauthorized);
        callback(response);
        return;
    }

    uint64_t userId{};

    try
    {
        // userId = JwtHandler::getUserId(tokenOpt.value());
        userId = std::stoull(userIdHeader);
        // LOG_DEBUG << "Extracted userId from header: " << userId;
        if (userId == 0)
        {
            throw std::invalid_argument("Invalid user ID");
        }
    }
    catch (const std::exception& e)
    {
        LOG_WARN << "Invalid token in handleGetUserInfo: " << e.what();

        Json::Value json;
        json["success"] = false;
        json["message"] = "Invalid internal user identity";

        auto response = drogon::HttpResponse::newHttpJsonResponse(json);
        response->setStatusCode(drogon::k401Unauthorized);
        callback(response);
        return;
    }

    // 3. 查询用户信息
    try
    {
        const std::optional<UserProfile> userProfileOpt = m_userService.getUserById(userId);

        if (!userProfileOpt.has_value())
        {
            Json::Value json;
            json["success"] = false;
            json["message"] = "User not found";

            auto response = drogon::HttpResponse::newHttpJsonResponse(json);
            response->setStatusCode(drogon::k404NotFound);
            callback(response);
            return;
        }

        // 4. 组装响应
        const UserProfile& userProfile = userProfileOpt.value();

        Json::Value json;
        json["success"] = true;
        json["data"]["nickname"] = userProfile.nickname;
        json["data"]["level"] = userProfile.level;
        json["data"]["roubles"] = userProfile.roubles;
        json["data"]["email"] = userProfile.email;

        auto response = drogon::HttpResponse::newHttpJsonResponse(json);
        response->setStatusCode(drogon::k200OK);
        callback(response);
        return;
    }
    catch (const drogon::orm::DrogonDbException& e)
    {
        LOG_ERROR << "Database error in handleGetUserInfo: " << e.base().what();

        Json::Value json;
        json["success"] = false;
        json["message"] = "Failed to retrieve user information";

        auto response = drogon::HttpResponse::newHttpJsonResponse(json);
        response->setStatusCode(drogon::k500InternalServerError);
        callback(response);
        return;
    }
    catch (const std::exception& e)
    {
        LOG_ERROR << "Unexpected error in handleGetUserInfo: " << e.what();

        Json::Value json;
        json["success"] = false;
        json["message"] = "Internal server error";

        auto response = drogon::HttpResponse::newHttpJsonResponse(json);
        response->setStatusCode(drogon::k500InternalServerError);
        callback(response);
        return;
    }
}

void UserController::handleUpdateUserInfo(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{
    /*
    // 1. 提取 Token
    const auto tokenOpt = AuthUtils::extractToken(req);

    if (!tokenOpt.has_value())
    {
        Json::Value json;
        json["success"] = false;
        json["message"] = "Missing or invalid Authorization header";

        auto response = drogon::HttpResponse::newHttpJsonResponse(json);
        response->setStatusCode(drogon::k401Unauthorized);
        callback(response);
        return;
    }
*/
    const auto userIdHeader = req->getHeader("X-User-Id");
    LOG_INFO << "[UserService] X-User-Id: " << (userIdHeader.empty() ? "<EMPTY>" : userIdHeader);
    if (userIdHeader.empty())
    {
        Json::Value json;
        json["success"] = false;
        json["message"] = "Missing internal user identity";

        auto response = drogon::HttpResponse::newHttpJsonResponse(json);
        response->setStatusCode(drogon::k401Unauthorized);
        callback(response);
        return;
    }

    uint64_t userId{};
    // 2. 检查 JSON
    const auto json = req->getJsonObject();

    if (!json || !json->isObject())
    {
        Json::Value responseJson;
        responseJson["success"] = false;
        responseJson["message"] = "Invalid JSON request body";

        auto response = drogon::HttpResponse::newHttpJsonResponse(responseJson);
        response->setStatusCode(drogon::k400BadRequest);
        callback(response);
        return;
    }

    // 3. 检查参数是否存在以及类型是否正确
    if (!json->isMember("username") || !(*json)["username"].isString() ||
        !json->isMember("nickname") || !(*json)["nickname"].isString())
    {
        Json::Value responseJson;
        responseJson["success"] = false;
        responseJson["message"] = "Missing or invalid username/nickname";

        auto response = drogon::HttpResponse::newHttpJsonResponse(responseJson);
        response->setStatusCode(drogon::k400BadRequest);
        callback(response);
        return;
    }

    const std::string username = (*json)["username"].asString();
    const std::string nickname = (*json)["nickname"].asString();

    // 4. 校验参数
    if (username.size() < 3 || username.size() > 32)
    {
        Json::Value responseJson;
        responseJson["success"] = false;
        responseJson["message"] = "Username must be between 3 and 32 bytes";

        auto response = drogon::HttpResponse::newHttpJsonResponse(responseJson);
        response->setStatusCode(drogon::k400BadRequest);
        callback(response);
        return;
    }

    if (nickname.empty() || nickname.size() > 64)
    {
        Json::Value responseJson;
        responseJson["success"] = false;
        responseJson["message"] = "Nickname must not be empty and must be at most 64 bytes";

        auto response = drogon::HttpResponse::newHttpJsonResponse(responseJson);
        response->setStatusCode(drogon::k400BadRequest);
        callback(response);
        return;
    }

    // 5. 验证 Token 并获取用户 ID

    try
    {
        // userId = JwtHandler::getUserId(tokenOpt.value());
        userId = std::stoull(userIdHeader);
        // LOG_DEBUG << "Extracted userId from header: " << userId;
        if (userId == 0)
        {
            throw std::invalid_argument("Invalid user ID");
        }
    }
    catch (const std::exception& e)
    {
        LOG_WARN << "Invalid token in handleUpdateUserInfo: " << e.what();

        Json::Value responseJson;
        responseJson["success"] = false;
        responseJson["message"] = "Invalid internal user identity";

        auto response = drogon::HttpResponse::newHttpJsonResponse(responseJson);
        response->setStatusCode(drogon::k401Unauthorized);
        callback(response);
        return;
    }

    // 6. 更新用户信息
    try
    {
        const UpdateUserInfoResult result =
            m_userService.updateUserInfo(userId, username, nickname);

        Json::Value responseJson;
        responseJson["success"] = (result == UpdateUserInfoResult::Success);

        drogon::HttpStatusCode statusCode = drogon::k500InternalServerError;

        switch (result)
        {
        case UpdateUserInfoResult::Success:
            responseJson["message"] = "用户资料已更新";
            statusCode = drogon::k200OK;
            break;

        case UpdateUserInfoResult::UserNotFound:
            responseJson["message"] = "用户不存在";
            statusCode = drogon::k404NotFound;
            break;

        case UpdateUserInfoResult::UsernameAlreadyExists:
            responseJson["message"] = "用户名已存在";
            statusCode = drogon::k409Conflict;
            break;

        case UpdateUserInfoResult::DatabaseError:
            responseJson["message"] = "数据库错误，请稍后再试";
            statusCode = drogon::k500InternalServerError;
            break;

        default:
            responseJson["message"] = "更新用户信息失败";
            statusCode = drogon::k500InternalServerError;
            break;
        }

        LOG_DEBUG << "handleUpdateUserInfo result: " << responseJson["message"].asString();

        auto response = drogon::HttpResponse::newHttpJsonResponse(responseJson);
        response->setStatusCode(statusCode);
        callback(response);
        return;
    }
    catch (const drogon::orm::DrogonDbException& e)
    {
        LOG_ERROR << "Database error in handleUpdateUserInfo: " << e.base().what();

        Json::Value responseJson;
        responseJson["success"] = false;
        responseJson["message"] = "Database error";

        auto response = drogon::HttpResponse::newHttpJsonResponse(responseJson);
        response->setStatusCode(drogon::k500InternalServerError);
        callback(response);
        return;
    }
    catch (const std::exception& e)
    {
        LOG_ERROR << "Unexpected error in handleUpdateUserInfo: " << e.what();

        Json::Value responseJson;
        responseJson["success"] = false;
        responseJson["message"] = "Internal server error";

        auto response = drogon::HttpResponse::newHttpJsonResponse(responseJson);
        response->setStatusCode(drogon::k500InternalServerError);
        callback(response);
        return;
    }
}

void UserController::handleChangeUserPassword(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{
    /*
    // 1. 提取 Token
    const auto tokenOpt = AuthUtils::extractToken(req);

    if (!tokenOpt.has_value())
    {
        Json::Value response;
        response["success"] = false;
        response["message"] = "未登录或登录凭证无效";

        auto res = drogon::HttpResponse::newHttpJsonResponse(response);
        res->setStatusCode(drogon::k401Unauthorized);
        callback(res);
        return;
    }
*/
    const auto userIdHeader = req->getHeader("X-User-Id");
    LOG_INFO << "[UserService] X-User-Id: " << (userIdHeader.empty() ? "<EMPTY>" : userIdHeader);
    if (userIdHeader.empty())
    {
        Json::Value json;
        json["success"] = false;
        json["message"] = "Missing internal user identity";

        auto response = drogon::HttpResponse::newHttpJsonResponse(json);
        response->setStatusCode(drogon::k401Unauthorized);
        callback(response);
        return;
    }

    uint64_t userId{};
    // 2. 解析 JSON
    const auto json = req->getJsonObject();

    if (!json || !json->isObject())
    {
        Json::Value response;
        response["success"] = false;
        response["message"] = "请求参数格式错误";

        auto res = drogon::HttpResponse::newHttpJsonResponse(response);
        res->setStatusCode(drogon::k400BadRequest);
        callback(res);
        return;
    }

    // 3. 检查必需字段及字段类型
    if (!json->isMember("currentPassword") || !(*json)["currentPassword"].isString() ||
        !json->isMember("newPassword") || !(*json)["newPassword"].isString())
    {
        Json::Value response;
        response["success"] = false;
        response["message"] = "缺少必要的密码参数";

        auto res = drogon::HttpResponse::newHttpJsonResponse(response);
        res->setStatusCode(drogon::k400BadRequest);
        callback(res);
        return;
    }

    // const std::string& token = tokenOpt.value();
    const std::string currentPassword = (*json)["currentPassword"].asString();
    const std::string newPassword = (*json)["newPassword"].asString();

    // 注意：绝对不要记录明文密码
    LOG_INFO << "UserController::handleChangeUserPassword: request received";

    // 4. 检查新密码
    if (newPassword.size() < 8)
    {
        Json::Value response;
        response["success"] = false;
        response["message"] = "新密码长度不能少于 8 位";

        auto res = drogon::HttpResponse::newHttpJsonResponse(response);
        res->setStatusCode(drogon::k400BadRequest);
        callback(res);
        return;
    }

    // 5. 验证 Token 并获取用户 ID
    try
    {
        userId = std::stoull(userIdHeader);
        // LOG_DEBUG << "Extracted userId from header: " << userId;
        if (userId == 0)
        {
            throw std::invalid_argument("Invalid user ID");
        }
    }
    catch (const std::exception& e)
    {
        LOG_WARN << "Invalid token during password change: " << e.what();

        Json::Value response;
        response["success"] = false;
        response["message"] = "登录凭证无效，请重新登录";

        auto res = drogon::HttpResponse::newHttpJsonResponse(response);
        res->setStatusCode(drogon::k401Unauthorized);
        callback(res);
        return;
    }

    try
    {
        // 6. 验证当前密码
        const bool isCurrentPassword = m_userService.checkOldPassword(userId, currentPassword);

        if (!isCurrentPassword)
        {
            Json::Value response;
            response["success"] = false;
            response["message"] = "当前密码错误";

            auto res = drogon::HttpResponse::newHttpJsonResponse(response);
            res->setStatusCode(drogon::k400BadRequest);
            callback(res);
            return;
        }

        // 7. 更新密码
        m_userService.updatePassword(userId, newPassword);

        // 8. 更新成功
        Json::Value response;
        response["success"] = true;
        response["message"] = "密码修改成功";

        auto res = drogon::HttpResponse::newHttpJsonResponse(response);
        res->setStatusCode(drogon::k200OK);
        callback(res);
        return;
    }
    catch (const drogon::orm::DrogonDbException& e)
    {
        LOG_ERROR << "Database error during password change: " << e.base().what();

        Json::Value response;
        response["success"] = false;
        response["message"] = "服务器暂时无法处理请求，请稍后再试";

        auto res = drogon::HttpResponse::newHttpJsonResponse(response);
        res->setStatusCode(drogon::k500InternalServerError);
        callback(res);
        return;
    }
    catch (const std::exception& e)
    {
        LOG_ERROR << "Unexpected error during password change: " << e.what();

        Json::Value response;
        response["success"] = false;
        response["message"] = "密码修改失败，请稍后再试";

        auto res = drogon::HttpResponse::newHttpJsonResponse(response);
        res->setStatusCode(drogon::k500InternalServerError);
        callback(res);
        return;
    }
}

// sk-a557feb62f0745f0802285edffa849db