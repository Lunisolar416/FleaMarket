
#include <chrono>
#include <iostream>
#include <thread>

#include "warehouse.grpc.pb.h"
#include <grpcpp/grpcpp.h>

class WarehouseServiceImpl final : public warehouse::WarehouseService::Service
{
  public:
    grpc::Status InitializeWarehouse(grpc::ServerContext* context,
                                     const warehouse::InitializeWarehouseRequest* request,
                                     warehouse::InitializeWarehouseResponse* response) override
    {
        (void) context;

        const auto userId = request->user_id();
        const auto width = request->width();
        const auto height = request->height();

        std::cout << "[WarehouseService] 收到初始化请求\n"
                  << "  user_id = " << userId << '\n'
                  << "  width   = " << width << '\n'
                  << "  height  = " << height << '\n';

        // 模拟数据库操作耗时。
        // 真实项目中，这里应执行仓库创建事务。
        std::this_thread::sleep_for(std::chrono::seconds(2));

        // 演示用的仓库 ID，不是真实数据库生成的 ID。
        response->set_success(true);
        response->set_warehouse_id(userId * 100);
        response->set_message("Warehouse initialized");

        std::cout << "[WarehouseService] 初始化完成\n";

        return grpc::Status::OK;
    }
};

int main()
{
    const std::string address = "0.0.0.0:50051";

    WarehouseServiceImpl service;
    grpc::ServerBuilder builder;

    builder.AddListeningPort(address, grpc::InsecureServerCredentials());

    builder.RegisterService(&service);

    auto server = builder.BuildAndStart();

    if (!server)
    {
        std::cerr << "Failed to start WarehouseService\n";
        return 1;
    }

    std::cout << "WarehouseService listening on " << address << '\n';

    server->Wait();
    return 0;
}
