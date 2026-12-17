#include "../include/GatewayController.h"
#include "../../util/AuthUtils.h"
#include "../../util/JwtHandle.h"
#include <json/value.h>
#include <string_view>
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
    auto token = AuthUtils::extractToken(req);
    // 统一 401 响应：注意 filter 必须调用 fcb（拦截）或 fccb（放行）二选一，
    // 否则请求会一直挂到超时
    auto reject = [&fcb](const char* msg)
    {
        Json::Value body;
        body["success"] = false;
        body["code"] = 1102;
        body["message"] = msg;
        auto resp = drogon::HttpResponse::newHttpJsonResponse(body);
        resp->setStatusCode(drogon::k401Unauthorized);
        resp->addHeader("WWW-Authenticate", "Bearer");
        fcb(resp);
    };

    if (!token.has_value())
    {
        reject("未登录：缺少 Authorization 或 token Cookie");
        return;
    }

    // 3. 网关只做粗校验（能不能解析、有没有过期），细校验交给业务服务
    try
    {
        (void) JwtHandler::getUserId(*token);
    }
    catch (const std::exception&)
    {
        reject("登录凭证无效或已过期");
        return;
    }

    fccb();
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
    forwardWithEnvelope(req, std::move(callback), "http://127.0.0.1:9002");
}
void GatewayController::updateUserInfo(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{
    forwardWithEnvelope(req, std::move(callback), "http://127.0.0.1:9002");
}
void GatewayController::changeUserPassword(
    const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{
    forwardWithEnvelope(req, std::move(callback), "http://127.0.0.1:9002");
}
void GatewayController::getInventory(const drogon::HttpRequestPtr& req,
                                     std::function<void(const drogon::HttpResponsePtr&)>&& callback)
{
    forwardWithEnvelope(req, std::move(callback), "http://127.0.0.1:9003");
}