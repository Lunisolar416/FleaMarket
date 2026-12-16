#include "../include/AuthController.h"
#include <drogon/drogon.h>
int main()
{
    for (const auto& name : drogon::DrClassMap::getAllClassName())
    {
        std::cout << "[Registered Class] " << name << '\n';
    }
    drogon::app().loadConfigFile("/home/lunisolar/cpp/FleaMarket/config/auth_config.json").run();
    return 0;
}