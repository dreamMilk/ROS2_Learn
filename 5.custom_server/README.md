# ROS2 Turtlesim 海龟巡逻控制项目

## 项目介绍
本项目是基于 ROS2 (Robot Operating System 2) 的入门级学习项目，通过 `turtlesim` 仿真器实现**服务端-客户端**架构的海龟巡逻控制功能：
- 自定义 ROS2 服务接口 `Patrol.srv`，用于客户端向服务端发送巡逻目标点（x/y 坐标）；
- 服务端节点接收目标点后，通过 PID 类的速度控制逻辑，驱动海龟从当前位置移动到目标点；
- 客户端节点定时生成随机目标点（范围限制在 turtlesim 画布内），并向服务端发起巡逻请求；
- 全程基于 C++ 开发，使用 ROS2 的 `ament_cmake` 构建系统。

## 环境要求
| 依赖项                | 版本/要求                          |
|-----------------------|------------------------------------|
| 操作系统              | Ubuntu 20.04 (Foxy) / 22.04 (Humble)|
| ROS2 版本             | Humble Hawksbill（推荐）/ Foxy Fitzroy |
| 编译工具              | ament_cmake、CMake ≥ 3.8           |
| C++ 标准              | C++17                              |
| 核心依赖包            | rclcpp、turtlesim、geometry_msgs    |

## 项目结构
```
5.custom_server/
├── server_interfaces/       # 自定义服务接口包
│   ├── CMakeLists.txt       # 接口编译配置
│   ├── package.xml          # 包依赖与元信息
│   ├── srv/
│   │   └── Patrol.srv       # 自定义Patrol服务接口（Request: target_x/target_y; Response: result）
│   └── LICENSE              # Apache 2.0 许可证
└── patrol_server/           # 核心功能包（服务端+客户端）
    ├── CMakeLists.txt       # 节点编译、依赖配置
    ├── package.xml          # 包依赖与元信息
    ├── src/
    │   ├── turtle_control.cpp  # 服务端节点：控制海龟移动、提供patrol服务
    │   └── patrol_client.cpp  # 客户端节点：发送随机目标点请求
    └── LICENSE              # Apache 2.0 许可证
```

### 自定义服务接口 `Patrol.srv`
（注：代码库中未直接给出 `.srv` 文件，根据业务逻辑补充）
```srv
# Request：客户端发送的目标点坐标
float32 target_x
float32 target_y
---
# Response：服务端返回的请求结果
uint8 result
uint8 SUCCESS=1
uint8 FAIL=0
```

## 编译步骤
### 1. 创建 ROS2 工作空间（若未创建）
```bash
mkdir -p ~/ros2_ws/src
cd ~/ros2_ws/src
```

### 2. 克隆/复制项目代码
将 `5.custom_server` 目录复制到 `~/ros2_ws/src` 下：
```bash
cp -r /path/to/5.custom_server ~/ros2_ws/src/
```

### 3. 编译工作空间
```bash
cd ~/ros2_ws
# 编译（仅编译本项目包，加快速度）
colcon build --packages-select server_interfaces patrol_server
# 编译后加载环境变量
source install/setup.bash
```

## 运行步骤
打开**三个终端**，分别执行以下命令（每个终端都需先 `source install/setup.bash`）：

### 终端 1：启动 turtlesim 仿真器
```bash
ros2 run turtlesim turtlesim_node
```

### 终端 2：启动海龟控制服务端
```bash
ros2 run patrol_server turtle_control
```
- 服务端启动后会创建名为 `patrol` 的 ROS2 服务；
- 订阅海龟位姿话题 `/turtle1/pose`，发布速度指令话题 `/turtle1/cmd_vel`。

### 终端 3：启动巡逻客户端
```bash
ros2 run patrol_server patrol_client
```
- 客户端每 10 秒生成一个随机目标点（x/y 范围 0~12，超出范围则请求失败）；
- 向 `patrol` 服务发起请求，服务端接收后驱动海龟移动到目标点。

## 核心代码解释
### 1. 服务端：`turtle_control.cpp`
- **节点初始化**：创建发布者（cmd_vel）、订阅者（pose）、定时器、Patrol 服务；
- **服务回调逻辑**：校验目标点坐标范围（0~12），合法则更新目标点，返回 SUCCESS/FAIL；
- **位姿回调逻辑**：计算当前位置到目标点的距离/角度，动态调整线速度/角速度，实现海龟移动；
- **速度限制**：线速度最大为 3.0 m/s，避免海龟移动过快。

### 2. 客户端：`patrol_client.cpp`
- **定时器逻辑**：每 10 秒触发一次服务请求；
- **服务请求流程**：先等待服务上线 → 生成随机目标点 → 异步发送请求 → 回调处理响应结果；
- **随机数生成**：基于系统时间初始化随机种子，保证每次运行目标点不同。

### 3. 自定义接口：`server_interfaces`
- `CMakeLists.txt` 中通过 `rosidl_generate_interfaces` 生成接口代码；
- `package.xml` 中声明 `rosidl_default_generators` 依赖，加入 `rosidl_interface_packages` 组。

## 许可证
本项目基于 **Apache License 2.0** 开源，详见各包下的 `LICENSE` 文件。

## 扩展建议
1. 优化速度控制算法（如加入 PID 参数调优），减少海龟移动的震荡；
2. 增加多目标点巡逻功能，客户端发送目标点列表，服务端依次执行；
3. 添加可视化：通过 RViz2 显示目标点、海龟轨迹；
4. 增加参数配置：将最大速度、距离阈值等参数通过 ROS2 参数服务器配置，无需修改代码。