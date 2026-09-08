#include "../include/UserController.h"
#include <drogon/drogon.h>
int main()
{
    UserController::registerRoutes();
    drogon::app().addListener("127.0.0.1", 9001);
    drogon::app().run();
    return 0;
}