
#include "RabbitMQClient.h"

#include <boost/asio/post.hpp>

#include <condition_variable>
#include <cstdint>
#include <exception>
#include <future>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <utility>
class RabbitMQClient::Handler final : public AMQP::LibBoostAsioHandler
{
  public:
    Handler(boost::asio::io_context& context, RabbitMQClient* owner)
        : AMQP::LibBoostAsioHandler(context), m_owner(owner)
    {
    }

    void onReady(AMQP::TcpConnection* connection) override
    {
        std::cout << "[RabbitMQ] Connection ready\n";
        m_owner->onConnectionReady(connection);
    }

    void onError(AMQP::TcpConnection* connection, const char* message) override
    {
        std::cerr << "[RabbitMQ] Connection error: " << (message ? message : "unknown error")
                  << '\n';

        m_owner->m_ready.store(false);
    }

  private:
    RabbitMQClient* m_owner;
};

RabbitMQClient::RabbitMQClient(std::string address, std::size_t maxPendingPublishes)
    : m_address(std::move(address)), m_maxPendingPublishes(maxPendingPublishes)
{
    if (m_address.empty())
    {
        throw std::invalid_argument("RabbitMQ address must not be empty");
    }

    if (m_maxPendingPublishes == 0)
    {
        throw std::invalid_argument("maxPendingPublishes must be greater than zero");
    }
}

RabbitMQClient::~RabbitMQClient()
{
    stop();
}

void RabbitMQClient::start()
{
    std::lock_guard<std::mutex> lock(m_lifecycleMutex);

    if (m_started.load())
    {
        return;
    }

    // 允许 io_context 在没有立即到达的网络事件时继续运行
    m_workGuard.emplace(boost::asio::make_work_guard(m_ioContext));

    m_started.store(true);

    try
    {
        m_ioThread = std::thread(
            [this]()
            {
                try
                {
                    m_ioContext.run();
                }
                catch (const std::exception& e)
                {
                    std::cerr << "[RabbitMQ] I/O loop exception: " << e.what() << '\n';

                    m_ready.store(false);
                }
            });

        boost::asio::post(m_ioContext,
                          [this]()
                          {
                              try
                              {
                                  m_handler = std::make_unique<Handler>(m_ioContext, this);

                                  m_connection = std::make_unique<AMQP::TcpConnection>(
                                      m_handler.get(), AMQP::Address(m_address));

                                  // TCP/AMQP 连接准备完成后，
                                  // Handler::onReady() 会创建 Channel。
                              }
                              catch (const std::exception& e)
                              {
                                  std::cerr << "[RabbitMQ] Initialization error: " << e.what()
                                            << '\n';
                              }
                          });
    }
    catch (...)
    {
        m_started.store(false);
        m_ready.store(false);

        m_ioContext.stop();

        if (m_ioThread.joinable())
        {
            m_ioThread.join();
        }

        m_workGuard.reset();
        throw;
    }
}

void RabbitMQClient::onConnectionReady(AMQP::TcpConnection* connection)
{
    if (!m_started.load() || connection != m_connection.get() || m_channel)
    {
        return;
    }

    m_channel = std::make_unique<AMQP::TcpChannel>(m_connection.get());

    m_channel->onError(
        [this](const char* message)
        {
            std::cerr << "[RabbitMQ] Channel error: " << (message ? message : "unknown error")
                      << '\n';

            m_ready.store(false);
        });

    m_channel->onReady([this]() { onChannelReady(); });
}

void RabbitMQClient::onChannelReady()
{
    if (!m_started.load() || !m_channel)
    {
        return;
    }

    std::cout << "[RabbitMQ] Channel ready\n";
    m_ready.store(true);

    // 先启动消费者
    auto consumers = std::move(m_pendingConsumers);
    m_pendingConsumers.clear();

    for (auto& request : consumers)
    {
        consumeImpl(std::move(request));
    }

    // 再处理等待连接的发布请求
    auto publishes = std::move(m_pendingPublishes);
    m_pendingPublishes.clear();

    for (auto& request : publishes)
    {
        publishImpl(std::move(request));
    }
}

bool RabbitMQClient::isStarted() const noexcept
{
    return m_started.load();
}

bool RabbitMQClient::isReady() const noexcept
{
    return m_ready.load();
}

bool RabbitMQClient::publish(std::string exchange, std::string routingKey, std::string message)
{
    std::lock_guard<std::mutex> lock(m_lifecycleMutex);

    if (!m_started.load())
    {
        std::cerr << "[RabbitMQ] Client is not started\n";
        return false;
    }

    // 限制尚未完成本地提交的发布请求数量
    std::size_t count = m_publishCount.load();

    while (true)
    {
        if (count >= m_maxPendingPublishes)
        {
            std::cerr << "[RabbitMQ] Publish queue is full\n";
            return false;
        }

        if (m_publishCount.compare_exchange_weak(count, count + 1))
        {
            break;
        }
    }

    PublishRequest request{std::move(exchange), std::move(routingKey), std::move(message)};

    try
    {
        boost::asio::post(m_ioContext,
                          [this, request = std::move(request)]() mutable
                          {
                              if (!m_started.load())
                              {
                                  m_publishCount.fetch_sub(1);
                                  return;
                              }

                              if (!m_ready.load() || !m_channel)
                              {
                                  m_pendingPublishes.push_back(std::move(request));
                                  return;
                              }

                              publishImpl(std::move(request));
                          });
    }
    catch (...)
    {
        m_publishCount.fetch_sub(1);
        throw;
    }

    // 仅表示已进入客户端的处理队列
    return true;
}

void RabbitMQClient::publishImpl(PublishRequest request)
{
    try
    {
        if (!m_channel || !m_ready.load())
        {
            m_pendingPublishes.push_back(std::move(request));
            return;
        }

        const bool accepted =
            m_channel->publish(request.exchange, request.routingKey, request.message);

        if (!accepted)
        {
            std::cerr << "[RabbitMQ] Publish rejected locally\n";
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "[RabbitMQ] Publish error: " << e.what() << '\n';
    }

    // 计数只跟踪客户端本地待处理请求，
    // 不表示 Broker 已经确认接收消息
    m_publishCount.fetch_sub(1);
}

bool RabbitMQClient::consume(std::string queue, MessageCallback callback)
{
    if (queue.empty() || !callback)
    {
        return false;
    }

    std::lock_guard<std::mutex> lock(m_lifecycleMutex);

    if (!m_started.load())
    {
        std::cerr << "[RabbitMQ] Client is not started\n";
        return false;
    }

    ConsumerRequest request{std::move(queue), std::move(callback)};

    boost::asio::post(m_ioContext,
                      [this, request = std::move(request)]() mutable
                      {
                          if (!m_started.load())
                          {
                              return;
                          }

                          if (!m_ready.load() || !m_channel)
                          {
                              m_pendingConsumers.push_back(std::move(request));
                              return;
                          }

                          consumeImpl(std::move(request));
                      });

    return true;
}

void RabbitMQClient::consumeImpl(ConsumerRequest request)
{
    if (!m_channel || !m_ready.load())
    {
        m_pendingConsumers.push_back(std::move(request));
        return;
    }

    // 在移动 request 前保留队列名
    const std::string queue = request.queue;

    m_channel->declareQueue(queue, AMQP::durable)
        .onSuccess(
            [this, request = std::move(request)](const std::string& queueName, uint32_t,
                                                 uint32_t) mutable
            {
                if (!m_started.load() || !m_channel)
                {
                    return;
                }

                std::cout << "[RabbitMQ] Queue declared: " << queueName << '\n';

                m_channel->setQos(1);

                m_channel->consume(queueName).onReceived(
                    [this, callback = std::move(request.callback)](
                        const AMQP::Message& message, uint64_t deliveryTag, bool redelivered)
                    {
                        if (!m_started.load() || !m_channel)
                        {
                            return;
                        }

                        handleMessage(message, deliveryTag, redelivered, callback);
                    });
            })
        .onError(
            [queue](const char* message)
            {
                std::cerr << "[RabbitMQ] Declare queue " << queue
                          << " failed: " << (message ? message : "unknown error") << '\n';
            });
}

void RabbitMQClient::handleMessage(const AMQP::Message& message, uint64_t deliveryTag,
                                   bool redelivered, const MessageCallback& callback)
{
    const std::string body(message.body(), message.bodySize());

    bool success = false;

    try
    {
        // 注意：该回调运行在 RabbitMQ I/O 线程。
        // 不要在这里执行耗时的同步数据库操作。
        success = callback(body);
    }
    catch (const std::exception& e)
    {
        std::cerr << "[RabbitMQ] Consumer exception: " << e.what() << '\n';
    }
    catch (...)
    {
        std::cerr << "[RabbitMQ] Unknown consumer exception\n";
    }

    if (!m_channel || !m_ready.load())
    {
        // 连接已失效时不能再可靠地 ACK。
        // Broker 会在连接断开后重新投递未确认消息。
        return;
    }

    if (success)
    {
        m_channel->ack(deliveryTag);
        return;
    }

    // 不重新入队。只有正确配置死信交换机时，
    // 失败消息才会进入死信队列。
    m_channel->reject(deliveryTag, false);

    std::cerr << "[RabbitMQ] Message rejected; redelivered=" << redelivered << '\n';
}

void RabbitMQClient::stop()
{
    std::unique_lock<std::mutex> lock(m_lifecycleMutex);

    // 必须先检查，不能先把 m_started 改成 false
    // 再发现当前正运行于 I/O 线程。
    // stop() 必须从外部线程调用，不能在 RabbitMQ 回调中调用。

    if (!m_started.load())
    {
        // 即使启动过程中出现异常，也要回收可连接线程
        if (m_ioThread.joinable())
        {
            lock.unlock();
            m_ioThread.join();
        }
        return;
    }

    m_started.store(false);
    m_ready.store(false);

    if (m_ioThread.joinable() && std::this_thread::get_id() == m_ioThread.get_id())
    {
        // 不允许在自己的 I/O 线程中 join 自己。
        // 调用方必须改为从应用管理线程调用 stop()。
        std::cerr << "[RabbitMQ] stop() must not run "
                     "inside the I/O thread\n";
        return;
    }

    auto done = std::make_shared<std::promise<void>>();
    auto future = done->get_future();

    // lifecycleMutex 保证所有先前被接受的请求都先于
    // 这个清理任务进入 io_context 队列。
    boost::asio::post(m_ioContext,
                      [this, done]()
                      {
                          // 在 I/O 线程中销毁依赖对象
                          m_channel.reset();
                          m_connection.reset();
                          m_handler.reset();

                          m_pendingPublishes.clear();
                          m_pendingConsumers.clear();
                          m_publishCount.store(0);

                          m_workGuard.reset();

                          // 这是立即停止事件循环，不是 AMQP 协议级优雅关闭。
                          m_ioContext.stop();

                          done->set_value();
                      });

    lock.unlock();

    future.wait();

    if (m_ioThread.joinable())
    {
        m_ioThread.join();
    }

    m_workGuard.reset();
}
