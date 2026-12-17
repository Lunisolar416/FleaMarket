#ifndef INVENTORY_CONTROLLER_H__
#define INVENTORY_CONTROLLER_H__

#include "InventoryService.h"
#include <drogon/HttpController.h>
class InventoryService;
class InventoryController : public drogon::HttpController<InventoryController>
{
  public:
    InventoryController() : m_inventoryservice(drogon::app().getDbClient()) {}
    METHOD_LIST_BEGIN;

    ADD_METHOD_TO(InventoryController::handleInventory, "/api/inventory", drogon::Get);

    METHOD_LIST_END;

  private:
    void handleInventory(const drogon::HttpRequestPtr& req,
                         std::function<void(const drogon::HttpResponsePtr&)>&& callback);

  private:
    InventoryService m_inventoryservice;
};

#endif // INVENTORY_CONTROLLER_H__