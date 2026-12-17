#include "../include/AuthPlugin.h"

#include <iostream>
#include <stdexcept>
#include <trantor/utils/Logger.h>

void AuthPlugin::initAndStart(const Json::Value& config)
{
    // ========================================================
    // 1. 初始化 RabbitMQ
    // ========================================================

    if (!config.isMember("address") || !config["address"].isString())
    {
        throw std::runtime_error("AuthPlugin: missing or invalid RabbitMQ address");
    }

    const std::string address = config["address"].asString();

    std::size_t maxPendingPublishes = 10000;

    if (config.isMember("max_pending_publishes"))
    {
        if (!config["max_pending_publishes"].isUInt64())
        {
            throw std::runtime_error("AuthPlugin: invalid max_pending_publishes");
        }

        maxPendingPublishes = config["max_pending_publishes"].asUInt64();
    }

    m_client = std::make_unique<RabbitMQClient>(address, maxPendingPublishes);

    m_client->start();

    // ========================================================
    // 2. 初始化 PostgreSQL
    // ========================================================

    auto dbClient = drogon::app().getDbClient();

    if (!dbClient)
    {
        throw std::runtime_error("AuthPlugin: PostgreSQL client not found");
    }

    m_authservice = std::make_unique<AuthService>(dbClient);

    // ========================================================
    // 3. 初始化 Redis
    // ========================================================

    m_redisClient = drogon::app().getRedisClient("auth_redis");

    if (!m_redisClient)
    {
        throw std::runtime_error("AuthPlugin: Redis client not found");
    }

    // ========================================================
    // 4. 初始化 Token 黑名单
    // ========================================================

    m_tokenBlacklist = std::make_shared<TokenBlackList>(m_redisClient);

    LOG_INFO << "[AuthPlugin] RabbitMQ producer started\n";
    LOG_INFO << "[AuthPlugin] PostgreSQL client initialized\n";
    LOG_INFO << "[AuthPlugin] Redis client initialized\n";
    LOG_INFO << "[AuthPlugin] TokenBlacklist initialized\n";
}

void AuthPlugin::shutdown()
{
    if (m_client)
    {
        // 必须从 RabbitMQ I/O 线程以外调用
        m_client->stop();
        m_client.reset();
    }
    // 2. 释放 TokenBlacklist
    m_tokenBlacklist.reset();

    // 3. 释放 RedisClient
    m_redisClient.reset();

    // 4. 释放 AuthService
    m_authservice.reset();

    LOG_INFO << "[AuthPlugin] Shutdown\n";
}

bool AuthPlugin::publish(const std::string& exchange, const std::string& routingKey,
                         const std::string& message)
{
    if (!m_client || !m_client->isStarted())
    {
        LOG_ERROR << "[AuthPlugin] Producer is not started\n";
        return false;
    }

    return m_client->publish(exchange, routingKey, message);
}