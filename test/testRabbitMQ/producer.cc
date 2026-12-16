#include <amqpcpp.h>
#include <amqpcpp/libboostasio.h>
#include <boost/asio/io_context.hpp>
#include <iostream>
#include <string>
#include <thread>

// 自定义 Handler 以捕获连接层错误（可选）
class MyHandler : public AMQP::LibBoostAsioHandler
{
  public:
    explicit MyHandler(boost::asio::io_context& ctx) : AMQP::LibBoostAsioHandler(ctx) {}
    void onError(AMQP::TcpConnection* connection, const char* message) override
    {
        std::cerr << "[Connection Error] " << message << std::endl;
    }
};

int main()
{
    boost::asio::io_context io;
    MyHandler handler(io);

    // 建立连接
    AMQP::TcpConnection connection(&handler, AMQP::Address("amqp://guest:guest@localhost:5672/"));

    // ---------- 生产者通道 ----------
    AMQP::TcpChannel producer(&connection);
    producer.onError([](const char* msg)
                     { std::cerr << "[Producer Channel] " << msg << std::endl; });
    producer.onReady(
        [&producer]()
        {
            // 声明一个持久化队列（若已存在则复用）
            producer.declareQueue("demo_queue", AMQP::durable)
                .onSuccess(
                    [&producer](const std::string& name, uint32_t, uint32_t)
                    {
                        std::cout << "[Producer] Queue declared: " << name << std::endl;
                        // 向默认交换机发布消息，路由键即队列名
                        producer.publish("", "demo_queue", "Hello from ASIO producer!");
                        std::cout << "[Producer] Message published." << std::endl;
                    })
                .onError([](const char* msg)
                         { std::cerr << "[Producer] declareQueue failed: " << msg << std::endl; });
        });

    // ---------- 消费者通道 ----------
    AMQP::TcpChannel consumer(&connection);
    consumer.onError([](const char* msg)
                     { std::cerr << "[Consumer Channel] " << msg << std::endl; });
    consumer.onReady(
        [&consumer]()
        {
            consumer.declareQueue("demo_queue", AMQP::durable)
                .onSuccess(
                    [&consumer](const std::string& name, uint32_t, uint32_t)
                    {
                        std::cout << "[Consumer] Consuming from: " << name << std::endl;
                        consumer.consume(name)
                            .onReceived(
                                [&consumer](const AMQP::Message& msg, uint64_t tag, bool)
                                {
                                    std::cout << "[Consumer] Received: "
                                              << std::string(msg.body(), msg.bodySize())
                                              << std::endl;
                                    consumer.ack(tag); // 手动确认，避免消息堆积
                                })
                            .onError(
                                [](const char* msg) {
                                    std::cerr << "[Consumer] consume failed: " << msg << std::endl;
                                });
                    })
                .onError([](const char* msg)
                         { std::cerr << "[Consumer] declareQueue failed: " << msg << std::endl; });
        });

    // 运行事件循环（会阻塞）
    std::cout << "Starting ASIO event loop..." << std::endl;
    io.run();

    return 0;
}