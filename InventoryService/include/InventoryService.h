#ifndef INVENTORY_SERVICE_H__
#define INVENTORY_SERVICE_H__
#include "../../util/RabbitMq/RabbitMQClient.h"
#include "InventoryRepository.h"
#include <cstdint>
#include <drogon/orm/DbClient.h>
#include <vector>
class InventoryRepository;

class InventoryItem
{
};

struct Inventory
{
    uint64_t userId;
    uint64_t width;
    uint64_t height;
    // 其他库存相关信息
    std::vector<InventoryItem> items;
};

class InventoryService
{
  public:
    explicit InventoryService(const drogon::orm::DbClientPtr& dbclient);
    std::optional<Inventory> getInitInventoryData(uint64_t userId);
    void initUserInventory(uint64_t userId, uint64_t width, uint64_t height);

  private:
    InventoryRepository m_userRepository;
};

#endif // INVENTORY_SERVICE_H_