#ifndef AUTH_PLUGIN_H__
#define AUTH_PLUGIN_H_

#include "../../util/RabbitMq/RabbitMQClient.h"
#include "AuthService.h"
#include "TokenBlacklist.h"
#include <drogon/drogon.h>
#include <drogon/plugins/Plugin.h>
#include <memory>
class AuthPlugin final : public drogon::Plugin<AuthPlugin>
{
  public:
    void initAndStart(const Json::Value& config) override;
    void shutdown() override;
    bool publish(const std::string& exchange, const std::string& routingKey,
                 const std::string& message);
    std::shared_ptr<TokenBlackList> getTokenBlacklist() const
    {
        return m_tokenBlacklist;
    }

  private:
    // RabbitMq
    std::unique_ptr<RabbitMQClient> m_client;
    // AuthService
    std::unique_ptr<AuthService> m_authservice;

    // Redis
    std::shared_ptr<drogon::nosql::RedisClient> m_redisClient;

    // TokenBlackList
    std::shared_ptr<TokenBlackList> m_tokenBlacklist;
};

#endif