#include <rclcpp/rclcpp.hpp>
#include <status_interfaces/msg/system_status.hpp>
#include <rclcpp/node.hpp>
#include <chrono>
#include <fstream>
#include <string>

using namespace std::chrono_literals;

struct SMemoryInfo
{
    double total;        // 总内存（MB）
    double free;         // 剩余内存（MB）
    double usagePercent; // 内存占用率
};

struct SNetworkTraffic
{
    double total_received; // 接收总量（MB）
    double total_sent;     // 发送总量（MB）
};

class CSystemStatusPublisher : public rclcpp::Node
{
private:
    rclcpp::Publisher<status_interfaces::msg::SystemStatus>::SharedPtr m_publisher;
    rclcpp::TimerBase::SharedPtr m_timerbase;

public:
    CSystemStatusPublisher(const std::string &nodeName);
    ~CSystemStatusPublisher();

private:
    void timeCallBack();

    double getCPUUsage();
    std::string getHostName();
    SMemoryInfo getMemoryInfo();
    SNetworkTraffic getNetworkTraffic();
};

CSystemStatusPublisher::CSystemStatusPublisher(const std::string &nodeName)
    : Node(nodeName)
{
    m_publisher = this->create_publisher<status_interfaces::msg::SystemStatus>("sys_status", 10);
    m_timerbase = this->create_wall_timer(1000ms, std::bind(&CSystemStatusPublisher::timeCallBack, this));
}

CSystemStatusPublisher::~CSystemStatusPublisher()
{
}

void CSystemStatusPublisher::timeCallBack()
{
    auto message = status_interfaces::msg::SystemStatus();
    message.stamp.sec = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    message.cpu_precent = getCPUUsage();
    message.host_name = getHostName();
    SMemoryInfo memoryInfo = getMemoryInfo();
    message.memory_available = memoryInfo.free;
    message.memory_percent = memoryInfo.usagePercent;
    message.memory_total = memoryInfo.total;
    SNetworkTraffic networkTraffic = getNetworkTraffic();
    message.net_receive = networkTraffic.total_received;
    message.net_sent = networkTraffic.total_sent;

    m_publisher->publish(message);
}

double CSystemStatusPublisher::getCPUUsage()
{
    static long long last_total = 0, last_idle = 0;

    std::ifstream stat_file("/proc/stat");
    std::string line;
    long long total = 0, idle = 0;

    if (std::getline(stat_file, line))
    {
        std::string cpu_label;
        long long user, nice, system, idle_time, iowait, irq, softirq, steal, guest, guest_nice;

        std::istringstream iss(line);
        iss >> cpu_label >> user >> nice >> system >> idle_time >> iowait >> irq >> softirq >> steal >> guest >> guest_nice;

        idle = idle_time + iowait;
        total = user + nice + system + idle + irq + softirq + steal;
    }

    if (last_total != 0)
    {
        long long total_diff = total - last_total;
        long long idle_diff = idle - last_idle;

        last_total = total;
        last_idle = idle;

        return (total_diff - idle_diff) * 100.0 / total_diff;
    }

    last_total = total;
    last_idle = idle;
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    return getCPUUsage(); // 递归调用获取首次有效值
}

std::string CSystemStatusPublisher::getHostName()
{
    char hostName[256];
    gethostname(hostName, sizeof(hostName));
    return std::string(hostName);
}

SMemoryInfo CSystemStatusPublisher::getMemoryInfo()
{
    SMemoryInfo mem = {0, 0, 0};
    std::ifstream meminfo("/proc/meminfo");
    std::string line;

    long long mem_total = 0, mem_free = 0, buffers = 0, cached = 0, sreclaimable = 0;

    while (std::getline(meminfo, line))
    {
        std::istringstream iss(line);
        std::string key;
        long long value;
        std::string unit;

        iss >> key >> value >> unit;

        if (key == "MemTotal:")
        {
            mem_total = value;
        }
        else if (key == "MemFree:")
        {
            mem_free = value;
        }
        else if (key == "Buffers:")
        {
            buffers = value;
        }
        else if (key == "Cached:")
        {
            cached = value;
        }
        else if (key == "SReclaimable:")
        { // 可回收的Slab内存
            sreclaimable = value;
        }
    }

    // 计算实际可用的缓存/缓冲内存
    long long cached_buffers = buffers + cached + sreclaimable;

    // 转换为MB（/proc/meminfo的单位是KB）
    mem.total = mem_total / 1024;
    mem.free = (mem_free + cached_buffers) / 1024;
    mem.usagePercent = (1.0 - (static_cast<double>(mem.free) / static_cast<double>(mem.total))) * 100.0;

    return mem;
}

SNetworkTraffic CSystemStatusPublisher::getNetworkTraffic()
{
    std::ifstream netfile("/proc/net/dev");
    std::string line;
    SNetworkTraffic traffic = {0, 0};

    // 跳过前两行（标题行）
    std::getline(netfile, line);
    std::getline(netfile, line);

    while (std::getline(netfile, line))
    {
        std::istringstream iss(line);
        std::string iface;
        unsigned long long recv_bytes, sent_bytes;
        std::vector<unsigned long long> other_stats(14, 0);

        // 解析接口名称（去掉末尾的冒号）
        iss >> iface;
        if (iface.back() == ':')
        {
            iface.pop_back();
        }

        // 跳过lo（回环接口）
        if (iface == "lo")
        {
            continue;
        }

        // 读取接收字节数和发送字节数
        // 格式: 接收字节数, 接收包数, ... (8个字段) | 发送字节数, 发送包数, ... (8个字段)
        if (iss >> recv_bytes)
        {
            // 跳过接下来的7个接收字段
            for (int i = 0; i < 7; ++i)
            {
                unsigned long long temp;
                iss >> temp;
            }

            // 读取发送字节数
            if (iss >> sent_bytes)
            {
                traffic.total_received += recv_bytes;
                traffic.total_sent += sent_bytes;
            }
        }
    }
    traffic.total_received /= 1024 * 1024;
    traffic.total_sent /= 1024 * 1024;
    return traffic;
}

int main(int argc, char const *argv[])
{
    rclcpp::init(argc, argv);
    CSystemStatusPublisher::SharedPtr node = std::make_shared<CSystemStatusPublisher>("status_publisher");
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}
