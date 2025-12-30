#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/twist.hpp>
#include <chrono>
#include <turtlesim/msg/pose.hpp>

using namespace std::chrono_literals;

class CTurtleCircleNode : public rclcpp::Node
{
public:
    explicit CTurtleCircleNode(const std::string &nodeName)
        : Node(nodeName),
          m_targetX(1.0),
          m_targetY(1.0),
          m_factorK(1.0),
          m_maxSpeed(3.0)
    {
        m_publisher = this->create_publisher<geometry_msgs::msg::Twist>("/turtle1/cmd_vel", 10);
        m_subscription = this->create_subscription<turtlesim::msg::Pose>("/turtle1/pose", 10, std::bind(&CTurtleCircleNode::handlePoseCallback, this, std::placeholders::_1));
        m_timerBase = this->create_wall_timer(1000ms, std::bind(&CTurtleCircleNode::timerCallBack, this));
    }

private:
    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr m_publisher;
    rclcpp::Subscription<turtlesim::msg::Pose>::SharedPtr m_subscription;
    rclcpp::TimerBase::SharedPtr m_timerBase;

    double m_targetX;
    double m_targetY;
    double m_factorK;
    double m_maxSpeed;

private:
    void timerCallBack()
    {
        // 定时执行任务
        auto message = geometry_msgs::msg::Twist();
        message.angular.z = 1.0;
        message.linear.x = 1.0;
        m_publisher->publish(message);
    }

    void handlePoseCallback(const turtlesim::msg::Pose::SharedPtr pose)
    {
        // 根据当前位置计算距离和角度
        float currentX = pose->x;
        float currentY = pose->y;
        RCLCPP_INFO(get_logger(), "当前x=%f,y=%f", currentX, currentY);

        double distance = std::sqrt(std::pow(currentX - m_targetX, 2) + std::pow(currentY - m_targetY, 2));
        double angle = std::atan2((m_targetY - currentY), (m_targetX - currentX)) - pose->theta;

        // 根据角度和距离调整角速度和线速度
        auto message = geometry_msgs::msg::Twist();
        if (distance <= 0.1)
        {
            return;
        }
        if (std::fabs(angle) > 0.2)
        {
            message.angular.z = std::fabs(angle);
        }
        else
        {
            message.linear.x = std::min(m_factorK * distance, m_maxSpeed);
        }
        RCLCPP_INFO(get_logger(), "当前角速度=%f,线速度=%f", message.angular.z, message.linear.x);
        // 发送消息给海龟，控制其运动
        m_publisher->publish(message);
    }
};

int main(int argc, char const *argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<CTurtleCircleNode>("turtle_circle");
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}
