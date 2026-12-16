#include "../include/GatewayController.h"
#include <drogon/drogon.h>
#include <iostream>
int main()
{
    drogon::app().loadConfigFile("/home/lunisolar/cpp/FleaMarket/config/gateway_config.json");
    drogon::app().setDocumentRoot("/home/lunisolar/cpp/FleaMarket/gateway/public");
    std::cout << "DocumentRoot: " << drogon::app().getDocumentRoot() << std::endl;
    drogon::app().run();
    return 0;
}