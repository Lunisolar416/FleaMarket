#include "../include/InventoryController.h"
#include "../../util/AuthUtils.h"
#include "../../util/JwtHandle.h"
#include "../include/InventoryService.h"
#include <drogon/HttpAppFramework.h>

void InventoryController::handleInventory(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{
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
    }*/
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

    // 查询用户id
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
        json["message"] = "Invalid or expired token";

        auto response = drogon::HttpResponse::newHttpJsonResponse(json);
        response->setStatusCode(drogon::k401Unauthorized);
        callback(response);
        return;
    }

    // 找到用户,查询库存
    auto inventoryOpt = m_inventoryservice.getInitInventoryData(userId);
    // 仓库不存在
    if (!inventoryOpt.has_value())
    {
        Json::Value json;
        json["success"] = false;
        json["message"] = "Inventory not found";

        auto response = drogon::HttpResponse::newHttpJsonResponse(json);
        response->setStatusCode(drogon::k404NotFound);
        callback(response);
        return;
    }

    const auto& inventory = inventoryOpt.value();

    Json::Value json(Json::objectValue);
    json["success"] = true;
    json["message"] = "获取仓库成功";

    Json::Value data(Json::objectValue);
    data["userId"] = Json::UInt64(inventory.userId);
    data["width"] = Json::UInt64(inventory.width);
    data["height"] = Json::UInt64(inventory.height);
    data["items"] = Json::Value(Json::arrayValue);
    Json::Value items(Json::arrayValue);

    data["items"] = std::move(items);
    json["data"] = std::move(data);

    auto response = drogon::HttpResponse::newHttpJsonResponse(json);
    response->setStatusCode(drogon::k200OK);
    callback(response);
}
