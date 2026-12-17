
#pragma once

#include <drogon/HttpRequest.h>
#include <optional>
#include <string>

namespace AuthUtils
{
// 提取请求中的 JWT
// 优先 Authorization Header，其次 Cookie
std::optional<std::string> extractToken(const drogon::HttpRequestPtr& req);
} // namespace AuthUtils
