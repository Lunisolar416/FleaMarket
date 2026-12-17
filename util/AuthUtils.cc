
#include "AuthUtils.h"

namespace AuthUtils
{
std::optional<std::string> extractToken(const drogon::HttpRequestPtr& req)
{
    // 1. 优先检查 Authorization Header
    const std::string auth = req->getHeader("Authorization");

    if (!auth.empty())
    {
        constexpr std::string_view prefix = "Bearer ";

        // Authorization 存在，但格式不正确，直接拒绝
        if (auth.size() <= prefix.size() || auth.compare(0, prefix.size(), prefix) != 0)
        {
            return std::nullopt;
        }

        std::string token = auth.substr(prefix.size());

        if (token.empty())
        {
            return std::nullopt;
        }

        return token;
    }

    // 2. Authorization 不存在，尝试 Cookie
    const std::string cookie = req->getCookie("token");

    if (cookie.empty())
    {
        return std::nullopt;
    }

    return cookie;
}
} // namespace AuthUtils
