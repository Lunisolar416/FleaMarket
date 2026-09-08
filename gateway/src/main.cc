#include "GatewayController.h"
#include <drogon/drogon.h>
#include <iostream>
int main()
{
    drogon::app().loadConfigFile("/home/lunisolar/cpp/FleaMarket/gateway/config.json");
    drogon::app().setDocumentRoot("/home/lunisolar/cpp/FleaMarket/gateway/public");
    std::cout << "DocumentRoot: " << drogon::app().getDocumentRoot() << std::endl;
    GatewayController::registerRoutes();
    drogon::app().run();
    return 0;
}