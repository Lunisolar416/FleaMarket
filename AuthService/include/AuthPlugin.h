#ifndef AUTH_PLUGIN_H__
#define AUTH_PLUGIN_H_

#include "../../util/RabbitMq/RabbitMQClient.h"
#include "AuthService.h"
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

  private:
    std::unique_ptr<RabbitMQClient> m_client;
    std::unique_ptr<AuthService> m_authservice;
};

#endif