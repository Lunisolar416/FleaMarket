#include "../include/InventoryController.h"
#include <drogon/drogon.h>
#include <iostream>
int main()
{
    drogon::app()
        .loadConfigFile("/home/lunisolar/cpp/FleaMarket/config/inventory_config.json")
        .run();

    return 0;
}