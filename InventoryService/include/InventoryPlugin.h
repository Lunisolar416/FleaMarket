#ifndef INVENTORY_PLUGIN_H__
#define INVENTORT_PLUGIN_H__

#include "../../util/RabbitMq/RabbitMQClient.h"
#include "InventoryService.h"
#include <drogon/drogon.h>
#include <drogon/plugins/Plugin.h>
#include <memory>
class InventoryService;
class InventoryPlugin final : public drogon::Plugin<InventoryPlugin>
{
  public:
    void initAndStart(const Json::Value& config) override;
    void shutdown() override;
    bool handleInitInventoryMessage(const std::string& message);

  private:
    std::unique_ptr<RabbitMQClient> m_client;
    std::unique_ptr<InventoryService> m_inventoryservice;
};

#endif //