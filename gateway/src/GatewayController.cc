#include "../include/GatewayController.h"
#include "../../util/AuthUtils.h"
#include "../../util/JwtHandle.h"
#include <drogon/drogon_callbacks.h>
#include <exception>
#include <json/value.h>
#include <string_view>
#include <trantor/utils/Logger.h>

namespace
{
// 管理异步认证期间的 Filter 回调生命周期
struct FilterCallbackState
{
    drogon::FilterCallback fcb;
    drogon::FilterChainCallback fccb;

    std::atomic_bool completed{false};

    FilterCallbackState(drogon::FilterCallback&& filterCallback,
                        drogon::FilterChainCallback&& chainCallback)
        : fcb(std::move(filterCallback)), fccb(std::move(chainCallback))
    {
    }

    // 拒绝请求
    void reject(const std::string& message, drogon::HttpStatusCode statusCode, int errorCode)
    {
        if (completed.exchange(true))
        {
            return;
        }

        Json::Value body;
        body["success"] = false;
        body["code"] = errorCode;
        body["message"] = message;

        auto response = drogon::HttpResponse::newHttpJsonResponse(body);
        response->setStatusCode(statusCode);

        if (statusCode == drogon::k401Unauthorized)
        {
            response->addHeader("WWW-Authenticate", "Bearer");
        }

        fcb(response);
    }
    void allow()
    {
        if (completed.exchange(true))
        {
            return;
        }

        fccb();
    }
};
} // namespace

void GatewayPlugin::initAndStart(const Json::Value& config)
{
    // 初始化redis
    m_redisClient = drogon::app().getRedisClient("gateway_redis");
    if (!m_redisClient)
    {
        throw std::runtime_error("GatewayPlugin: Redis client not found");
    }

    // 初始化 token黑名单
    m_tokenBlacklist = std::make_shared<TokenBlackList>(m_redisClient);

    LOG_INFO << "[GatewayPlugin] Redis client initialized\n";
    LOG_INFO << "[GatewayPlugin] TokenBlacklist initialized\n";
}

void GatewayPlugin::shutdown()
{
    // 释放 token黑名单
    m_tokenBlacklist.reset();

    // 释放 redis client
    m_redisClient.reset();

    LOG_INFO << "[GatewayPlugin] Shutdown\n";
}

void AuthFilter::doFilter(const drogon::HttpRequestPtr& req, drogon::FilterCallback&& fcb,
                          drogon::FilterChainCallback&& fccb)
{
    /* 使上下游提取到的token保持一直
    // 1. 从 Authorization: Bearer xxx 取 token
    std::string token = req->getHeader("Authorization");
    constexpr std::string_view prefix = "Bearer ";
    if (token.size() > prefix.size() && token.compare(0, prefix.size(), prefix) == 0)
    {
        token = token.substr(prefix.size());
    }

    // 2. 兼容 Cookies 方案
    if (token.empty())
    {
        token = req->getCookie("token");
    }
    */

    // 1.保存两个 Filter 回调，保证异步操作期间它们仍然有效。
    auto callbackState = std::make_shared<FilterCallbackState>(std::move(fcb), std::move(fccb));
    // 2. 提取token
    auto token = AuthUtils::extractToken(req);

    if (!token.has_value())
    {
        callbackState->reject("未登录：缺少 Authorization 或 token Cookie",
                              drogon::k401Unauthorized, 1102);
        return;
    }

    // 3. 验证 JWT，解析用户身份。
    JwtClaims claims;
    try
    {
        claims = JwtHandler::verify(*token);
    }
    catch (const std::exception& e)
    {
        callbackState->reject(std::string("无效的 JWT: ") + e.what(), drogon::k401Unauthorized,
                              1103);
        return;
    }
    // 4. 检查必要的 Claims。
    if (claims.userId == 0 || claims.jti.empty())
    {
        callbackState->reject("登录凭证无效", drogon::k401Unauthorized, 1102);
        return;
    }

    // 5.获取plugin
    auto* plugin = drogon::app().getPlugin<GatewayPlugin>();
    if (plugin == nullptr)
    {
        LOG_ERROR << "[AuthFilter] GatewayPlugin unavailable";

        callbackState->reject("认证服务暂时不可用", drogon::k503ServiceUnavailable, 1103);
        return;
    }

    // 6.检查黑名单
    auto blacklist = plugin->getTokenBlacklist();
    if (!blacklist)
    {
        LOG_ERROR << "[AuthFilter] TokenBlackList unavailable";

        callbackState->reject("认证服务暂时不可用", drogon::k503ServiceUnavailable, 1103);
        return;
    }
    // 7. 异步查询 Redis 黑名单。

    try
    {
        blacklist->isRevoked(claims.jti,
                             [callbackState, req, userId = claims.userId](BlacklistStatus status)
                             {
                                 switch (status)
                                 {
                                 case BlacklistStatus::NotRevoked:
                                 {
                                     // 只有 JWT 验证成功且未被撤销，才保存用户身份。
                                     req->attributes()->insert("userId", userId);

                                     LOG_DEBUG << "[AuthFilter] Authentication passed";

                                     callbackState->allow();
                                     break;
                                 }

                                 case BlacklistStatus::Revoked:
                                 {
                                     callbackState->reject("登录凭证已失效，请重新登录",
                                                           drogon::k401Unauthorized, 1102);
                                     break;
                                 }

                                 case BlacklistStatus::Error:
                                 default:
                                 {
                                     // Redis 查询异常时拒绝放行。
                                     callbackState->reject("认证服务暂时不可用",
                                                           drogon::k503ServiceUnavailable, 1103);
                                     break;
                                 }
                                 }
                             });
    }
    catch (const std::exception& e)
    {
        LOG_ERROR << "[AuthFilter] Blacklist query exception: " << e.what();
        callbackState->reject("认证服务暂时不可用", drogon::k503ServiceUnavailable, 1103);
        return;
    }
}

namespace
{
// 统一响应信封（在网关这一层做，业务服务不用各自实现一遍）
//   { "success": bool, "code": int, "message": str, "data": {...业务原始响应...} }
// 同时把业务字段铺在顶层，老前端读 data.result / data.width 不会挂。
void forwardWithEnvelope(const drogon::HttpRequestPtr& req,
                         std::function<void(const drogon::HttpResponsePtr&)>&& callback,
                         const std::string& upstream)
{
    auto wrapped = [callback](const drogon::HttpResponsePtr& resp) mutable
    {
        if (!resp)
        {
            Json::Value out;
            out["success"] = false;
            out["code"] = 1502;
            out["message"] = "上游服务无响应";
            out["data"] = Json::Value();
            auto r = drogon::HttpResponse::newHttpJsonResponse(out);
            r->setStatusCode(drogon::k502BadGateway);
            callback(r);
            return;
        }

        const auto bodyPtr = resp->getJsonObject();
        if (!bodyPtr)
        {
            // 非 JSON（静态文件、代理错误页）原样返回，别包装
            callback(resp);
            return;
        }
        const Json::Value& body = *bodyPtr;

        const auto status = resp->statusCode();
        const bool ok = status >= 200 && status < 300;

        Json::Value out;
        out["success"] = ok;
        out["code"] = ok ? 0 : static_cast<int>(status);
        if (body.isMember("message"))
        {
            out["message"] = body["message"];
        }
        else
        {
            out["message"] = ok ? "ok" : "error";
        }
        // 上游服务有的自己已经包了一层 {success, data}，这里要展开，
        // 否则前端拿到的是 data.data.nickname，读 data.nickname 就是 undefined
        const bool nested = body.isObject() && body.isMember("data") && body["data"].isObject();
        out["data"] = nested ? body["data"] : body;

        // 兼容老前端：业务字段同时铺在顶层
        if (body.isObject())
        {
            const Json::Value& flat = nested ? body["data"] : body;
            for (const auto& key : flat.getMemberNames())
            {
                if (key != "success" && key != "code" && key != "data" && key != "message" &&
                    !out.isMember(key))
                {
                    out[key] = flat[key];
                }
            }
        }

        auto r = drogon::HttpResponse::newHttpJsonResponse(out);
        r->setStatusCode(status);
        callback(r);
    };

    drogon::app().forward(req, std::move(wrapped), upstream);
}
void forwardAuthenticatedWithEnvelope(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback, const std::string& upstream)
{
    uint64_t userId = 0;

    try
    {
        // 获取 AuthFilter 验证后保存的用户 ID
        userId = req->attributes()->get<uint64_t>("userId");

        if (userId == 0)
        {
            throw std::runtime_error("Invalid userId");
        }
    }
    catch (const std::exception& e)
    {
        LOG_ERROR << "[Gateway] Failed to get userId: " << e.what();

        Json::Value body;
        body["success"] = false;
        body["code"] = 1102;
        body["message"] = "Missing authenticated user identity";

        auto response = drogon::HttpResponse::newHttpJsonResponse(body);
        response->setStatusCode(drogon::k401Unauthorized);
        callback(response);
        return;
    }

    // 删除客户端可能伪造的 Header
    req->removeHeader("X-User-Id");

    // 添加 Gateway 验证后的真实用户 ID
    req->addHeader("X-User-Id", std::to_string(userId));

    LOG_DEBUG << "[Gateway] Forwarding authenticated request, userId: " << userId;

    // 调用原来的公共转发函数
    forwardWithEnvelope(req, std::move(callback), upstream);
}
} // namespace

void GatewayController::registerGateway(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{
    std::cout << "========== registerGateway called ==========" << std::endl;
    auto resp = drogon::HttpResponse::newHttpResponse();
    forwardWithEnvelope(req, std::move(callback), "http://127.0.0.1:9001");
}
void GatewayController::loginGateway(const drogon::HttpRequestPtr& req,
                                     std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{
    std::cout << "========== loginGateway called ==========" << std::endl;
    forwardWithEnvelope(req, std::move(callback), "http://127.0.0.1:9001");
}
void GatewayController::logout(const drogon::HttpRequestPtr& req,
                               std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{
    forwardWithEnvelope(req, std::move(callback), "http://127.0.0.1:9001");
}
/*
void GatewayController::checkToken(const drogon::HttpRequestPtr& req,
                                   std::function<void(const drogon::HttpResponsePtr&)>&&
callback)
{
    forwardWithEnvelope(req, std::move(callback), "http://127.0.0.1:9001");
}*/
void GatewayController::getUserInfo(const drogon::HttpRequestPtr& req,
                                    std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{
    std::cout << "========== getUserInfo called ==========" << std::endl;
    forwardAuthenticatedWithEnvelope(req, std::move(callback), "http://127.0.0.1:9002");
}
void GatewayController::updateUserInfo(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{
    forwardAuthenticatedWithEnvelope(req, std::move(callback), "http://127.0.0.1:9002");
}
void GatewayController::changeUserPassword(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{
    forwardAuthenticatedWithEnvelope(req, std::move(callback), "http://127.0.0.1:9002");
}
void GatewayController::getInventory(const drogon::HttpRequestPtr& req,
                                     std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{
    forwardAuthenticatedWithEnvelope(req, std::move(callback), "http://127.0.0.1:9003");
}