
#include <chrono>
#include <condition_variable>
#include <iostream>
#include <memory>
#include <mutex>
#include <thread>

#include "warehouse.grpc.pb.h"
#include <grpcpp/grpcpp.h>

struct RpcState
{
    grpc::ClientContext context;
    warehouse::InitializeWarehouseRequest request;
    warehouse::InitializeWarehouseResponse response;

    std::mutex mutex;
    std::condition_variable cv;
    bool completed = false;
    grpc::Status status;
};

int main()
{
    auto channel = grpc::CreateChannel("127.0.0.1:50051", grpc::InsecureChannelCredentials());

    auto stub = warehouse::WarehouseService::NewStub(channel);

    auto state = std::make_shared<RpcState>();

    // 设置 RPC 截止时间，防止请求无限等待。
    state->context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(5));

    state->request.set_user_id(10001);
    state->request.set_width(20);
    state->request.set_height(60);

    std::cout << "[AuthService] 开始注册用户 10001\n";

    // 异步发起 RPC：这里不会等待服务端处理完毕。
    stub->async()->InitializeWarehouse(&state->context, &state->request, &state->response,
                                       [state](grpc::Status status)
                                       {
                                           // 此回调在 RPC 完成时执行。
                                           {
                                               std::lock_guard<std::mutex> lock(state->mutex);
                                               state->status = std::move(status);
                                               state->completed = true;
                                           }

                                           state->cv.notify_one();
                                       });

    std::cout << "[AuthService] RPC 已提交\n";
    std::cout << "[AuthService] 继续执行其他注册逻辑...\n";

    // 模拟继续处理其他业务。
    for (int i = 1; i <= 4; ++i)
    {
        std::cout << "[AuthService] 处理其他任务 " << i << '\n';

        std::this_thread::sleep_for(std::chrono::milliseconds(300));
    }

    // 示例程序需要等待回调，以便安全读取结果并退出。
    // 这不是发起 RPC 时的同步等待，而是主函数收尾。
    {
        std::unique_lock<std::mutex> lock(state->mutex);

        state->cv.wait(lock, [&state] { return state->completed; });
    }

    if (!state->status.ok())
    {
        std::cerr << "[AuthService] 仓库初始化 RPC 失败: " << state->status.error_message() << '\n';

        // 实际业务中，应将任务记录为待重试，
        // 而不是因为仓库初始化失败就撤销用户注册。
        return 1;
    }

    if (!state->response.success())
    {
        std::cerr << "[AuthService] 仓库初始化未成功: " << state->response.message() << '\n';
        return 1;
    }

    std::cout << "[AuthService] 仓库初始化成功\n"
              << "  warehouse_id = " << state->response.warehouse_id() << '\n'
              << "  message = " << state->response.message() << '\n';

    return 0;
}
