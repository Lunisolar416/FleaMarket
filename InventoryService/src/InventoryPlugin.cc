#include "../include/InventoryPlugin.h"
#include "RabbitMQClient.h"
#include <drogon/HttpAppFramework.h>
#include <functional>
#include <json/reader.h>
#include <json/value.h>
#include <memory>
#include <trantor/utils/Logger.h>
void InventoryPlugin::initAndStart(const Json::Value& config)
{

    auto dbclient = drogon::app().getDbClient();
    m_inventoryservice = std::make_unique<InventoryService>(dbclient);

    const std::string address = config.get("address", "amqp://guest:guest@127.0.0.1/").asString();

    const std::string queue = config.get("queue", "inventory.init").asString();
    m_client = std::make_unique<RabbitMQClient>(address);

    m_client->start();

    const bool init_register =
        m_client->consume(queue, std::bind(&InventoryPlugin::handleInitInventoryMessage, this,
                                           std::placeholders::_1));
    if (!init_register)
    {
        throw std::runtime_error("注册库存消息消费者失败");
    }
}

bool InventoryPlugin::handleInitInventoryMessage(const std::string& message)
{
    try
    {
        Json::Value json;
        Json::Reader reader;
        if (!reader.parse(message, json))
        {
            LOG_ERROR << "Failed to parse JSON message: " << reader.getFormattedErrorMessages();
            return false;
        }
        if (!json.isMember("userid") || !json.isMember("width") || !json.isMember("height"))
        {
            LOG_ERROR << "Missing required fields in JSON message: " << message;
            return false;
        }
        const auto userId = json["userid"].asUInt64();
        const auto width = json["width"].asUInt64();
        const auto height = json["height"].asUInt64();

        if (width <= 0 || height <= 0)
        {
            LOG_ERROR << "invalid inventory dimensions";
            return false;
        }

        m_inventoryservice->initUserInventory(userId, width, height);
        return true;
    }
    catch (const std::exception& e)
    {
        LOG_ERROR << "init users inventory failed" << e.what();
        return false;
    }
}

void InventoryPlugin::shutdown()
{
    if (m_client)
    {
        m_client->stop();
        m_client.reset();
    }
}