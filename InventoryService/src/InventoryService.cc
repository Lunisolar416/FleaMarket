#include "../include/InventoryService.h"

#include <iostream>
#include <json/json.h>
#include <optional>
#include <trantor/utils/Logger.h>

InventoryService::InventoryService(const drogon::orm::DbClientPtr& dbclient)
    : m_userRepository(dbclient)
{
}

std::optional<Inventory> InventoryService::getInitInventoryData(uint64_t userId)
{
    LOG_INFO << "Fetching initial inventory data for user: " << userId;
    if (userId == 0 && userId > 1000000000)
    {
        throw std::invalid_argument("Invalid userId");
    }

    auto stash = m_userRepository.getInventory(userId);
    if (!stash.has_value())
    {
        LOG_WARN << "No inventory found for user: " << userId;
        return std::nullopt;
    }
    Inventory inventory;
    inventory.userId = static_cast<uint64_t>(stash->getValueOfUserId());
    inventory.width = static_cast<uint64_t>(stash->getValueOfWidth());
    inventory.height = static_cast<uint64_t>(stash->getValueOfHeight());
    std::cout << "InventoryService::getInitInventoryData: userId=" << inventory.userId
              << ", width=" << inventory.width << ", height=" << inventory.height << "\n";
    return inventory;
}

void InventoryService::initUserInventory(uint64_t userId, uint64_t width, uint64_t height)
{
    LOG_INFO << "Initialize inventory for user: " << userId << ", width: " << width
             << ", height: " << height << '\n';

    // TODO:
    // 1. 校验 width、height 是否在允许范围内。
    if (userId == 0)
    {
        throw std::invalid_argument("Invalid userId");
    }

    if (width == 0 || width > 100 || height == 0 || height > 100)
    {
        throw std::invalid_argument("Invalid inventory dimensions");
    }
    // 2. 在数据库中创建玩家仓库。
    bool created = m_userRepository.initInventory(userId, width, height);
    if (!created)
    {
        LOG_ERROR << "Failed to create inventory for user: " << userId;
        return;
    }
    LOG_INFO << "[InventoryService] Successfully created inventory for user: " << userId;
    // 初始化库存成功后,可以在这里发送消息到RabbitMQ,通知其他服务仓库已经创建成功
    // 然后初始化初始金钱
}