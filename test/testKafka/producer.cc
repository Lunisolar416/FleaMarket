
#include <iostream>
#include <memory>
#include <string>

#include <librdkafka/rdkafkacpp.h>

int main()
{
    std::string error;

    // 创建 Kafka 配置对象
    std::unique_ptr<RdKafka::Conf> conf(RdKafka::Conf::create(RdKafka::Conf::CONF_GLOBAL));

    if (!conf)
    {
        std::cerr << "创建 Kafka 配置失败\n";
        return 1;
    }

    // 设置 Kafka Broker 地址
    if (conf->set("bootstrap.servers", "127.0.0.1:9092", error) != RdKafka::Conf::CONF_OK)
    {
        std::cerr << "配置 Broker 失败: " << error << '\n';
        return 1;
    }

    // 创建生产者
    std::unique_ptr<RdKafka::Producer> producer(RdKafka::Producer::create(conf.get(), error));

    if (!producer)
    {
        std::cerr << "创建生产者失败: " << error << '\n';
        return 1;
    }

    // 创建 Topic 对象
    std::unique_ptr<RdKafka::Topic> topic(
        RdKafka::Topic::create(producer.get(), "market-events", nullptr, error));

    if (!topic)
    {
        std::cerr << "创建 Topic 对象失败: " << error << '\n';
        return 1;
    }

    // 模拟市场上架事件
    const std::string message =
        R"({"event_type":"ListingCreated","listing_id":80001,"seller_id":1001,"price":500000})";

    // 发送消息到 Kafka
    const RdKafka::ErrorCode result = producer->produce(
        topic.get(),
        RdKafka::Topic::PARTITION_UA, // 由 Kafka 选择分区
        RdKafka::Producer::RK_MSG_COPY, const_cast<char*>(message.data()), message.size(),
        nullptr,  // 不指定消息 Key
        nullptr); // 不使用消息回调

    if (result != RdKafka::ERR_NO_ERROR)
    {
        std::cerr << "发送失败: " << RdKafka::err2str(result) << '\n';
        return 1;
    }

    // 处理发送队列，等待消息完成发送
    producer->flush(10000);

    std::cout << "已提交消息: " << message << '\n';

    return 0;
}
