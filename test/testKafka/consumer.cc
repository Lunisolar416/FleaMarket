
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include <librdkafka/rdkafkacpp.h>

int main()
{
    std::string error;

    // 创建全局配置
    std::unique_ptr<RdKafka::Conf> conf(RdKafka::Conf::create(RdKafka::Conf::CONF_GLOBAL));

    if (!conf)
    {
        std::cerr << "创建 Kafka 配置失败\n";
        return 1;
    }

    // 配置 Broker 地址
    if (conf->set("bootstrap.servers", "127.0.0.1:9092", error) != RdKafka::Conf::CONF_OK)
    {
        std::cerr << "配置 Broker 失败: " << error << '\n';
        return 1;
    }

    // 每个消费者组使用一个独立的组 ID
    if (conf->set("group.id", "market-demo-group", error) != RdKafka::Conf::CONF_OK)
    {
        std::cerr << "配置消费者组失败: " << error << '\n';
        return 1;
    }

    // 没有已提交的消费位移时，从最早的消息开始读取
    if (conf->set("auto.offset.reset", "earliest", error) != RdKafka::Conf::CONF_OK)
    {
        std::cerr << "配置消费起点失败: " << error << '\n';
        return 1;
    }

    // 创建消费者
    std::unique_ptr<RdKafka::KafkaConsumer> consumer(
        RdKafka::KafkaConsumer::create(conf.get(), error));

    if (!consumer)
    {
        std::cerr << "创建消费者失败: " << error << '\n';
        return 1;
    }

    // 订阅 Topic
    std::vector<std::string> topics = {"market-events"};

    RdKafka::ErrorCode result = consumer->subscribe(topics);

    if (result != RdKafka::ERR_NO_ERROR)
    {
        std::cerr << "订阅失败: " << RdKafka::err2str(result) << '\n';
        return 1;
    }

    std::cout << "等待 market-events 消息，按 Ctrl+C 退出\n";

    while (true)
    {
        // 最多等待 1 秒
        std::unique_ptr<RdKafka::Message> message(consumer->consume(1000));

        if (message->err() == RdKafka::ERR_NO_ERROR)
        {
            // payload 不是以 '\0' 结尾的 C 字符串，必须使用长度
            std::string payload(static_cast<const char*>(message->payload()), message->len());

            std::cout << "收到消息: " << payload << '\n';
        }
        else if (message->err() != RdKafka::ERR__TIMED_OUT)
        {
            std::cerr << "消费异常: " << message->errstr() << '\n';
        }
    }

    // 实际上面的循环不会自然结束。
    // 程序退出时由 KafkaConsumer 析构函数释放资源。
    consumer->close();

    return 0;
}
