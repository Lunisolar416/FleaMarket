#include "../include/InventoryRepository.h"
#include "../../models/PlayerStashes.h"
#include <drogon/orm/Mapper.h>
InventoryRepository::InventoryRepository(const drogon::orm::DbClientPtr& dbclient)
    : m_dbclient(dbclient)
{
}

std::optional<drogon_model::flea_market::PlayerStashes> InventoryRepository::getInventory(
    uint64_t userId)
{
    drogon::orm::Mapper<drogon_model::flea_market::PlayerStashes> mapper(m_dbclient);
    auto results = mapper.findBy(drogon::orm::Criteria("user_id", drogon::orm::CompareOperator::EQ,
                                                       static_cast<int64_t>(userId)));
    if (results.empty())
    {
        return std::nullopt;
    }
    return results.front();
}
bool InventoryRepository::initInventory(uint64_t userId, uint64_t width, uint64_t height)
{
    /*
        ON CONFLICT (user_id) DO NOTHING 是 PostgreSQL 提供的 冲突处理机制，通常称为 UPSERT
       语法的一部分。尝试插入数据，如果 user_id 发生唯一性冲突，就什么也不做，不报错。
    防止rabbitmq重复发送消息导致重复创建仓库
    */
    auto result = m_dbclient->execSqlSync("INSERT INTO player_stashes (user_id, width, height) "
                                          "VALUES ($1, $2, $3) "
                                          "ON CONFLICT (user_id) DO NOTHING",
                                          static_cast<int64_t>(userId), static_cast<short>(width),
                                          static_cast<short>(height));
    // 初始化库存成功返回true,失败返回false,失败可能是因为仓库已经存在

    return result.affectedRows() > 0;
}