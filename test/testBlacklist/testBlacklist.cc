
#include "../../util/TokenBlacklist/TokenBlacklist.h"

#include <drogon/nosql/RedisClient.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <future>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>

// ============================================================
// 测试工具
// ============================================================

namespace
{

constexpr auto CALLBACK_TIMEOUT = std::chrono::seconds(5);

int passedCount = 0;
int failedCount = 0;

// 获取当前 Unix 时间（秒）
int64_t currentTimestamp()
{
    return std::chrono::duration_cast<std::chrono::seconds>(
               std::chrono::system_clock::now().time_since_epoch())
        .count();
}

// 生成唯一测试 jti，避免不同测试之间相互影响
std::string makeTestJti()
{
    static std::atomic<uint64_t> counter{0};

    return "test_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) +
           "_" + std::to_string(counter.fetch_add(1));
}

// 等待异步回调，超时后抛出异常
template <typename Result, typename Start>
Result waitForCallback(Start&& start)
{
    auto promise = std::make_shared<std::promise<Result>>();
    auto future = promise->get_future();

    start(
        [promise](Result result)
        {
            try
            {
                promise->set_value(result);
            }
            catch (...)
            {
                // 防止重复设置 promise 时产生异常
            }
        });

    if (future.wait_for(CALLBACK_TIMEOUT) != std::future_status::ready)
    {
        throw std::runtime_error("Async callback timeout");
    }

    return future.get();
}

// 统一执行测试并统计结果
template <typename Test>
void runTest(const std::string& name, Test&& test)
{
    std::cout << "\n[ RUN      ] " << name << '\n';

    try
    {
        test();

        ++passedCount;
        std::cout << "[       OK ] " << name << '\n';
    }
    catch (const std::exception& e)
    {
        ++failedCount;
        std::cerr << "[  FAILED  ] " << name << " : " << e.what() << '\n';
    }
    catch (...)
    {
        ++failedCount;
        std::cerr << "[  FAILED  ] " << name << " : Unknown exception\n";
    }
}

void require(bool condition, const std::string& message)
{
    if (!condition)
    {
        throw std::runtime_error(message);
    }
}

BlacklistStatus checkRevoked(TokenBlackList& blacklist, const std::string& jti)
{
    return waitForCallback<BlacklistStatus>([&](auto callback)
                                            { blacklist.isRevoked(jti, callback); });
}

RevokeStatus revokeToken(TokenBlackList& blacklist, const std::string& jti, int64_t expiresAt)
{
    return waitForCallback<RevokeStatus>([&](auto callback)
                                         { blacklist.revoke(jti, expiresAt, callback); });
}

} // namespace

// ============================================================
// 主测试程序
// ============================================================

int main()
{
    std::cout << "========================================\n";
    std::cout << "       TokenBlackList Test Suite\n";
    std::cout << "========================================\n";

    // 1. 创建 Redis Client
    auto redisClient = drogon::nosql::RedisClient::newRedisClient(
        trantor::InetAddress("127.0.0.1", 6379), 1, "", 0, "");

    if (!redisClient)
    {
        std::cerr << "Failed to create Redis Client\n";
        return 1;
    }

    // 2. 创建 TokenBlackList
    TokenBlackList blacklist(redisClient);

    // ========================================================
    // A. 基础功能测试
    // ========================================================

    // TC01：查询不存在的 jti
    runTest("TC01 - Check non-existent jti",
            [&]()
            {
                const auto jti = makeTestJti();

                const auto status = checkRevoked(blacklist, jti);

                require(status == BlacklistStatus::NotRevoked, "Expected NotRevoked");
            });

    // TC02：正常撤销 Token
    runTest("TC02 - Revoke valid token",
            [&]()
            {
                const auto jti = makeTestJti();

                const auto status = revokeToken(blacklist, jti, currentTimestamp() + 60);

                require(status == RevokeStatus::Success, "Expected Success");
            });

    // TC03：查询已撤销 Token
    runTest(
        "TC03 - Check revoked token",
        [&]()
        {
            const auto jti = makeTestJti();

            require(revokeToken(blacklist, jti, currentTimestamp() + 60) == RevokeStatus::Success,
                    "Initial revoke failed");

            require(checkRevoked(blacklist, jti) == BlacklistStatus::Revoked, "Expected Revoked");
        });

    // TC04：重复撤销同一个 Token
    runTest("TC04 - Revoke same token twice",
            [&]()
            {
                const auto jti = makeTestJti();
                const auto expiresAt = currentTimestamp() + 60;

                require(revokeToken(blacklist, jti, expiresAt) == RevokeStatus::Success,
                        "First revoke failed");

                require(revokeToken(blacklist, jti, expiresAt) == RevokeStatus::Success,
                        "Second revoke failed");

                require(checkRevoked(blacklist, jti) == BlacklistStatus::Revoked,
                        "Expected Revoked");
            });

    // TC05：不同 jti 相互独立
    runTest("TC05 - Different jti isolation",
            [&]()
            {
                const auto jtiA = makeTestJti();
                const auto jtiB = makeTestJti();

                require(revokeToken(blacklist, jtiA, currentTimestamp() + 60) ==
                            RevokeStatus::Success,
                        "Revoke A failed");

                require(checkRevoked(blacklist, jtiA) == BlacklistStatus::Revoked,
                        "A should be revoked");

                require(checkRevoked(blacklist, jtiB) == BlacklistStatus::NotRevoked,
                        "B should not be revoked");
            });

    // ========================================================
    // B. 参数合法性测试
    // ========================================================

    // TC06：空 jti 撤销
    runTest("TC06 - Revoke empty jti",
            [&]()
            {
                const auto status = revokeToken(blacklist, "", currentTimestamp() + 60);

                require(status == RevokeStatus::InvalidJti, "Expected InvalidJti");
            });

    // TC07：空 jti 查询
    runTest("TC07 - Check empty jti",
            [&]()
            {
                const auto status = checkRevoked(blacklist, "");

                require(status == BlacklistStatus::Error, "Expected Error");
            });

    // TC08：包含非法字符的 jti
    runTest("TC08 - Revoke jti with invalid characters",
            [&]()
            {
                const auto status = revokeToken(blacklist, "invalid jti!", currentTimestamp() + 60);

                require(status == RevokeStatus::InvalidJti, "Expected InvalidJti");
            });

    // TC09：超长 jti
    runTest("TC09 - Revoke oversized jti",
            [&]()
            {
                const std::string jti(129, 'a');

                const auto status = revokeToken(blacklist, jti, currentTimestamp() + 60);

                require(status == RevokeStatus::InvalidJti, "Expected InvalidJti");
            });

    // TC10：已经过期的 Token
    runTest("TC10 - Revoke expired token",
            [&]()
            {
                const auto status = revokeToken(blacklist, makeTestJti(), currentTimestamp() - 60);

                require(status == RevokeStatus::InvalidExpiration, "Expected InvalidExpiration");
            });

    // TC11：过期时间等于当前时间
    runTest("TC11 - Revoke token with current expiration",
            [&]()
            {
                const auto status = revokeToken(blacklist, makeTestJti(), currentTimestamp());

                require(status == RevokeStatus::InvalidExpiration, "Expected InvalidExpiration");
            });

    // ========================================================
    // C. TTL 测试
    // ========================================================

    // TC12：正常设置 TTL
    runTest("TC12 - Set normal TTL",
            [&]()
            {
                const auto jti = makeTestJti();

                const auto status = revokeToken(blacklist, jti, currentTimestamp() + 60);

                require(status == RevokeStatus::Success, "Revoke failed");

                require(checkRevoked(blacklist, jti) == BlacklistStatus::Revoked,
                        "Redis key should exist");
            });

    // TC13：TTL 自动过期
    runTest("TC13 - TTL automatic expiration",
            [&]()
            {
                const auto jti = makeTestJti();

                require(revokeToken(blacklist, jti, currentTimestamp() + 3) ==
                            RevokeStatus::Success,
                        "Revoke failed");

                require(checkRevoked(blacklist, jti) == BlacklistStatus::Revoked,
                        "Token should initially be revoked");

                // 等待 TTL 到期，额外留出时间避免秒级取整误差
                std::this_thread::sleep_for(std::chrono::seconds(5));

                require(checkRevoked(blacklist, jti) == BlacklistStatus::NotRevoked,
                        "Token should expire automatically");
            });

    // TC14：重复撤销后更新 TTL
    runTest(
        "TC14 - Revoke again and refresh TTL",
        [&]()
        {
            const auto jti = makeTestJti();

            require(revokeToken(blacklist, jti, currentTimestamp() + 3) == RevokeStatus::Success,
                    "First revoke failed");

            require(revokeToken(blacklist, jti, currentTimestamp() + 8) == RevokeStatus::Success,
                    "Second revoke failed");

            std::this_thread::sleep_for(std::chrono::seconds(4));

            require(checkRevoked(blacklist, jti) == BlacklistStatus::Revoked,
                    "Token should still be revoked after original expiration");

            std::this_thread::sleep_for(std::chrono::seconds(6));

            require(checkRevoked(blacklist, jti) == BlacklistStatus::NotRevoked,
                    "Token should expire after refreshed TTL");
        });

    // ========================================================
    // D. Redis Client 异常测试
    // ========================================================

    // TC15：Redis Client 为空时查询
    runTest("TC15 - Check with null Redis client",
            [&]()
            {
                TokenBlackList nullBlacklist(nullptr);

                const auto status = checkRevoked(nullBlacklist, makeTestJti());

                require(status == BlacklistStatus::Error, "Expected Error");
            });

    // TC16：Redis Client 为空时撤销
    runTest("TC16 - Revoke with null Redis client",
            [&]()
            {
                TokenBlackList nullBlacklist(nullptr);

                const auto status =
                    revokeToken(nullBlacklist, makeTestJti(), currentTimestamp() + 60);

                require(status == RevokeStatus::Error, "Expected Error");
            });

    // ========================================================
    // E. 回调安全性测试
    // ========================================================

    // TC17：用户回调抛出异常，不应影响测试进程
    runTest("TC17 - Callback exception safety",
            [&]()
            {
                const auto jti = makeTestJti();

                auto promise = std::make_shared<std::promise<void>>();
                auto future = promise->get_future();

                blacklist.isRevoked(jti,
                                    [promise](BlacklistStatus)
                                    {
                                        promise->set_value();
                                        throw std::runtime_error("Test callback exception");
                                    });

                require(future.wait_for(CALLBACK_TIMEOUT) == std::future_status::ready,
                        "Callback was not invoked");
            });

    // ========================================================
    // 测试结果
    // ========================================================

    std::cout << "\n========================================\n";
    std::cout << "              Test Summary\n";
    std::cout << "========================================\n";

    std::cout << "Total  : " << passedCount + failedCount << '\n';
    std::cout << "Passed : " << passedCount << '\n';
    std::cout << "Failed : " << failedCount << '\n';

    std::cout << "========================================\n";

    return failedCount == 0 ? 0 : 1;
}
