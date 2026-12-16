#include "../include/AuthPlugin.h"

#include <iostream>
#include <stdexcept>

void AuthPlugin::initAndStart(const Json::Value& config)
{
    // 读取 RabbitMQ 连接地址
    if (!config.isMember("address") || !config["address"].isString())
    {
        throw std::runtime_error("AuthPlugin: missing or invalid RabbitMQ address");
    }

    const std::string address = config["address"].asString();

    // 读取发布队列上限
    std::size_t maxPendingPublishes = 10000;

    if (config.isMember("max_pending_publishes"))
    {
        if (!config["max_pending_publishes"].isUInt64())
        {
            throw std::runtime_error("AuthPlugin: invalid max_pending_publishes");
        }

        maxPendingPublishes = config["max_pending_publishes"].asUInt64();
    }

    // 创建 RabbitMQ 客户端
    m_client = std::make_unique<RabbitMQClient>(address, maxPendingPublishes);
    auto dbClient = drogon::app().getDbClient();
    m_authservice = std::make_unique<AuthService>(dbClient);
    // 启动异步连接
    m_client->start();

    std::cout << "[AuthPlugin] RabbitMQ producer started\n";
}

void AuthPlugin::shutdown()
{
    if (m_client)
    {
        // 必须从 RabbitMQ I/O 线程以外调用
        m_client->stop();
        m_client.reset();
    }

    std::cout << "[AuthPlugin] Shutdown\n";
}

bool AuthPlugin::publish(const std::string& exchange, const std::string& routingKey,
                         const std::string& message)
{
    if (!m_client || !m_client->isStarted())
    {
        std::cerr << "[AuthPlugin] Producer is not started\n";
        return false;
    }

    return m_client->publish(exchange, routingKey, message);
}