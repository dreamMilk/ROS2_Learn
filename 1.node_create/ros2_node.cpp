#include <iostream>
#include <rclcpp/rclcpp.hpp>

int main(int args,char** argv){
    std::cout << "node节点开始运行" << std::endl;
    rclcpp::init(args,argv);
    auto node = std::make_shared<rclcpp::Node>("cpp_node");
    RCLCPP_INFO(node->get_logger(),"hello,ros2-node");
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}