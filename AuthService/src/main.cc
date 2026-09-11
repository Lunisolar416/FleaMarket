#include "../include/AuthController.h"
#include <drogon/drogon.h>
int main()
{
    drogon::app()
        .loadConfigFile("/home/lunisolar/cpp/FleaMarket/config/config.json")
        .addListener("127.0.0.1", 9001)
        .run();
    return 0;
}