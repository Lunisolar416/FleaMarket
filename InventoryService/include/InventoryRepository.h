#ifndef INVENTORY_REPOSITORY_H__
#define INVENTORY_REPOSITORY_H__

#include "../../models/PlayerStashes.h"
#include <drogon/drogon.h>
#include <drogon/orm/DbClient.h>
class InventoryRepository
{

  public:
    explicit InventoryRepository(const drogon::orm::DbClientPtr& dbclient);

    bool initInventory(uint64_t userId, uint64_t width, uint64_t height);

    std::optional<drogon_model::flea_market::PlayerStashes> getInventory(uint64_t userId);

  private:
    drogon::orm::DbClientPtr m_dbclient;
};

#endif