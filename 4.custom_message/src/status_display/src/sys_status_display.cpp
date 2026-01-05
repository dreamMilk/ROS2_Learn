#include <QApplication>
#include <QString>
#include <QLabel>
#include <rclcpp/rclcpp.hpp>
#include <status_interfaces/msg/system_status.hpp>

class CSysStatusDisplay : public rclcpp::Node
{
private:
    rclcpp::Subscription<status_interfaces::msg::SystemStatus>::SharedPtr m_subscription;
    QLabel *m_label;

private:
    void handleSystemStatus(const status_interfaces::msg::SystemStatus::SharedPtr systemStatus);

public:
    CSysStatusDisplay();
    ~CSysStatusDisplay() = default;
};

void CSysStatusDisplay::handleSystemStatus(const status_interfaces::msg::SystemStatus::SharedPtr systemStatus)
{
    std::stringstream strStream;
    strStream << "============数据展示面板===============" << std::endl
              << "时间：" << systemStatus->stamp.sec << "s" << std::endl
              << "机器名：" << systemStatus->host_name << std::endl
              << "CPU使用率：" << systemStatus->cpu_precent << "%" << std::endl
              << "MEM使用率：" << systemStatus->memory_percent << "%" << std::endl
              << "MEM剩余空间：" << systemStatus->memory_available << "MB" << std::endl
              << "MEM总空间：" << systemStatus->memory_total << "MB" << std::endl
              << "网络接收数据包大小：" << systemStatus->net_receive << "MB" << std::endl
              << "网络发送数据包大小：" << systemStatus->net_sent << "MB" << std::endl
              << "=======================================" << std::endl;
    m_label->setText(QString::fromLocal8Bit(strStream.str().c_str()));
    m_label->show();
}

CSysStatusDisplay::CSysStatusDisplay() : rclcpp::Node("sys_status_display")
{
    m_label = new QLabel();
    m_subscription = this->create_subscription<status_interfaces::msg::SystemStatus>("sys_status", 10, std::bind(&CSysStatusDisplay::handleSystemStatus, this, std::placeholders::_1));
}

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    QApplication app(argc, argv);
    auto node = std::make_shared<CSysStatusDisplay>();
    std::thread spin_thread([&]() -> void
                            { rclcpp::spin(node); });
    spin_thread.detach();
    app.exec();
    return 0;
}
