#include <rclcpp/rclcpp.hpp>
#include <server_interfaces/srv/patrol.hpp>
#include <chrono>
#include <ctime>

using namespace std::chrono_literals;

using Patrol = server_interfaces::srv::Patrol;

class CPatrolClient : public rclcpp::Node
{
private:
    rclcpp::TimerBase::SharedPtr m_timer;
    rclcpp::Client<Patrol>::SharedPtr m_client;

public:
    CPatrolClient(/* args */);
    ~CPatrolClient();
};

CPatrolClient::CPatrolClient() : Node("turtle_controller")
{
    std::srand(time(NULL));
    m_client = this->create_client<Patrol>("patrol", 10);
    m_timer = this->create_wall_timer(10s, [this]() -> void
                                      {
                                        RCLCPP_INFO(this->get_logger(),"开始运行...");
                                        while(!this->m_client->wait_for_service(1s)){
                                            RCLCPP_INFO(this->get_logger(),"等待服务上线中...");
                                            if(!rclcpp::ok()){
                                                RCLCPP_ERROR(this->get_logger(),"等待服务上线过程，服务挂了");
                                                return;
                                            }
                                            
                                        }
                                        auto request = std::make_shared<server_interfaces::srv::Patrol::Request>(); 
                                        request->target_x = rand() % 15;
                                        request->target_y = rand() % 15;
                                        RCLCPP_INFO(this->get_logger(),"准备好目标点%f,%f",request->target_x,request->target_y);
                                        this->m_client->async_send_request(request,[this](rclcpp::Client<Patrol>::SharedFuture result_future){
                                            auto response = result_future.get();
                                            if(response->result == Patrol::Response::SUCCESS){
                                                RCLCPP_INFO(this->get_logger(),"请求巡逻目标点成功");
                                            }
                                            if(response->result == Patrol::Response::FAIL){
                                                RCLCPP_INFO(this->get_logger(),"请求巡逻目标点失败");
                                            }
                                        }); });
}

CPatrolClient::~CPatrolClient()
{
}

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<CPatrolClient>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}
