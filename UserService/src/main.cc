#include "../include/UserController.h"
#include <drogon/drogon.h>
#include <iostream>
int main()
{
    drogon::app()
        .loadConfigFile("/home/lunisolar/cpp/FleaMarket/config/config.json")
        .addListener("127.0.0.1", 9002)
        .run();
    return 0;
}