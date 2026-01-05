# ROS 2 系统状态监控项目

## 项目简介
这是一个基于 ROS 2 (Robot Operating System 2) 的练手项目，实现了**系统状态数据采集、自定义消息发布、Qt 界面展示**的完整流程。项目通过采集主机的 CPU 使用率、内存信息、网络流量等系统状态，封装为自定义 ROS 2 消息并发布，同时通过 Qt 界面订阅并可视化展示这些数据。

### 核心功能
- 采集系统核心状态：CPU 使用率、内存总量/可用量/使用率、网络收发流量、主机名
- 自定义 ROS 2 消息类型 `SystemStatus` 封装系统状态数据
- 周期性发布系统状态消息（1Hz）
- Qt 图形界面实时订阅并展示系统状态数据

## 项目结构
```
4.custom_message/
├── src/
│   ├── status_interfaces/       # 自定义消息接口包
│   │   ├── msg/
│   │   │   └── SystemStatus.msg # 系统状态消息定义
│   │   ├── CMakeLists.txt
│   │   ├── package.xml
│   │   └── LICENSE
│   ├── status_publisher/        # 状态发布器包
│   │   ├── src/
│   │   │   └── sys_status_publisher.cpp # 数据采集与消息发布逻辑
│   │   ├── CMakeLists.txt
│   │   ├── package.xml
│   │   └── LICENSE
│   └── status_display/          # 状态展示器包（Qt 界面）
│       ├── src/
│       │   └── sys_status_display.cpp # 订阅消息并 Qt 展示
│       ├── CMakeLists.txt
│       ├── package.xml
│       └── LICENSE
└── README.md                    # 项目说明文档
```

## 环境依赖
### 基础环境
- Ubuntu 20.04 / 22.04（适配 ROS 2 发行版）
- ROS 2 Humble / Galactic / Foxy（推荐 Humble）
- C++17 及以上编译器
- CMake 3.8 及以上

### 第三方依赖
- Qt5（Widgets 组件）
- ROS 2 核心依赖：`rclcpp`、`ament_cmake`、`rosidl_default_generators`
- 系统工具：`procps`（读取 /proc 系统文件，一般 Ubuntu 自带）

## 编译与运行

### 1. 工作空间准备
```bash
# 创建并进入 ROS 2 工作空间（若未创建）
mkdir -p ~/ros2_ws/src
cd ~/ros2_ws/src

# 将本项目复制到 src 目录下
cp -r /path/to/4.custom_message ./
```

### 2. 安装依赖
```bash
# 安装 Qt5
sudo apt install libqt5widgets5 qtbase5-dev

# 安装 ROS 2 依赖（根据发行版调整）
sudo apt install ros-humble-rclcpp ros-humble-ament-cmake ros-humble-rosidl-default-generators
```

### 3. 编译项目
```bash
cd ~/ros2_ws
colcon build --packages-select status_interfaces status_publisher status_display

# 编译后加载环境变量
source install/setup.bash
```

### 4. 运行节点
#### 终端 1：启动状态发布节点
```bash
ros2 run status_publisher status_publisher
```

#### 终端 2：启动 Qt 展示节点
```bash
ros2 run status_display status_display
```

## 核心模块说明

### 1. 自定义消息（status_interfaces）
`SystemStatus.msg` 定义了系统状态数据结构，核心字段：
```
builtin_interfaces/Time stamp       # 时间戳
float64 cpu_precent                 # CPU 使用率（%）
string host_name                    # 主机名
float64 memory_total                # 总内存（MB）
float64 memory_available            # 可用内存（MB）
float64 memory_percent              # 内存使用率（%）
float64 net_receive                 # 网络接收总量（MB）
float64 net_sent                    # 网络发送总量（MB）
```

### 2. 状态发布器（status_publisher）
- 核心类：`CSystemStatusPublisher`（继承 `rclcpp::Node`）
- 数据采集逻辑：
  - CPU 使用率：读取 `/proc/stat` 计算
  - 内存信息：读取 `/proc/meminfo` 计算（含缓存/缓冲）
  - 网络流量：读取 `/proc/net/dev` 汇总非回环接口数据
- 发布频率：1Hz，话题名：`sys_status`

### 3. 状态展示器（status_display）
- 基于 Qt5 实现图形界面，通过 `QLabel` 展示数据
- 订阅 `sys_status` 话题，实时更新界面数据
- 多线程处理：ROS 2 节点自旋在独立线程，避免阻塞 Qt 事件循环

## 常见问题解决

### 1. 编译时 Qt5 找不到
- 检查 CMakeLists.txt 中 `find_package(Qt5 REQUIRED COMPONENTS Widgets)` 是否存在
- 执行 `pkg-config --cflags --libs Qt5Widgets` 验证 Qt5 路径
- 若仍报错，手动指定 Qt5 路径：
  ```cmake
  set(Qt5_DIR /usr/lib/x86_64-linux-gnu/cmake/Qt5)
  ```

### 2. 运行时 Qt 界面乱码
- 代码中使用 `QString::fromLocal8Bit` 适配中文编码，若仍乱码，设置系统编码：
  ```bash
  export LC_ALL=zh_CN.UTF-8
  ```

### 3. 数据采集失败（/proc 文件读取错误）
- 确保运行用户有 `/proc` 文件读取权限（一般默认有）
- 检查系统是否为 Linux（/proc 为 Linux 特有）

## 许可证
本项目基于 Apache License 2.0 开源协议，详见各包下的 LICENSE 文件。

## 扩展建议
1. 增加更多系统状态采集（磁盘使用率、进程数、GPU 使用率）
2. 优化 Qt 界面（表格/图表展示、数据刷新动画、阈值告警）
3. 增加参数配置（发布频率、数据采集周期、界面样式）
4. 加入单元测试（验证数据采集逻辑、消息收发）
5. 支持多机通信（跨主机发布/订阅系统状态）