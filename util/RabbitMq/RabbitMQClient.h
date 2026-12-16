
#ifndef RABBITMQ_CLIENT_H_
#define RABBITMQ_CLIENT_H_

#include <amqpcpp.h>
#include <amqpcpp/libboostasio.h>

#include <boost/asio/executor_work_guard.hpp>
#include <boost/asio/io_context.hpp>

#include <atomic>
#include <cstddef>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

class RabbitMQClient final
{
  public:
    using ptr = std::shared_ptr<RabbitMQClient>;

    // 返回 true：业务处理成功，可以 ACK
    // 返回 false：业务处理失败，拒绝消息
    using MessageCallback = std::function<bool(const std::string&)>;

    explicit RabbitMQClient(std::string address, std::size_t maxPendingPublishes = 10000);

    ~RabbitMQClient();

    RabbitMQClient(const RabbitMQClient&) = delete;
    RabbitMQClient& operator=(const RabbitMQClient&) = delete;

    // 启动客户端；连接建立是异步的
    void start();

    // 停止客户端。必须从 I/O 线程之外调用
    void stop();

    // 返回 true 仅表示请求被客户端接受，不代表 Broker 已确认
    bool publish(std::string exchange, std::string routingKey, std::string message);

    // 注册队列消费者；业务回调运行在 RabbitMQ I/O 线程
    bool consume(std::string queue, MessageCallback callback);

    bool isStarted() const noexcept;
    bool isReady() const noexcept;

  private:
    class Handler;

    using WorkGuard = boost::asio::executor_work_guard<boost::asio::io_context::executor_type>;

    struct PublishRequest
    {
        std::string exchange;
        std::string routingKey;
        std::string message;
    };

    struct ConsumerRequest
    {
        std::string queue;
        MessageCallback callback;
    };

    // 以下方法只能由 RabbitMQ I/O 线程调用
    void onConnectionReady(AMQP::TcpConnection* connection);
    void onChannelReady();

    void publishImpl(PublishRequest request);
    void consumeImpl(ConsumerRequest request);

    void handleMessage(const AMQP::Message& message, uint64_t deliveryTag, bool redelivered,
                       const MessageCallback& callback);

    boost::asio::io_context m_ioContext;
    std::optional<WorkGuard> m_workGuard;

    // 生命周期顺序：Handler -> Connection -> Channel
    // 析构顺序必须反过来
    std::unique_ptr<Handler> m_handler;
    std::unique_ptr<AMQP::TcpConnection> m_connection;
    std::unique_ptr<AMQP::TcpChannel> m_channel;

    const std::string m_address;
    const std::size_t m_maxPendingPublishes;

    std::thread m_ioThread;

    std::atomic<bool> m_started{false};
    std::atomic<bool> m_ready{false};
    std::atomic<std::size_t> m_publishCount{0};

    std::vector<PublishRequest> m_pendingPublishes;
    std::vector<ConsumerRequest> m_pendingConsumers;

    // 串行化 start/stop 与向 io_context 投递任务的操作
    std::mutex m_lifecycleMutex;
};

#endif
