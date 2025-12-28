## 1. 使用命令创建package
ros2 pkg create cpp_node --build-type ament_cmake --license Apache-2.0 --dependencies rclcpp
大致介绍常用命令参数，ros2 pkg create是ros2的package创建命令，cpp_node是package名称，build-type是语言类型，license是package发行证书，dependencies是package依赖的package名称

## 2. CMakeLists文件说明
    ament_target_dependencies(cpp_node rclcpp)
    等价于
    target_include_directories(cpp_node PUBLIC ${rclcpp_INCLUDE_DIRS})
    target_link_libraries(cpp_node ${rclcpp_LIBRARIES})

使用ament_target_dependencies可以简化CMakeLists文件的书写

    install(TARGETS cpp_node DESTINATION lib/${PROJECT_NAME})

使用install命令可以在编译链接后将可执行文件拷贝到install文件夹下

## 3. 编译和运行
编译需要在package路径的上一级进行

    编译cpp_node包需要在package_create路径下进行
    package_create
    |-cpp_node

编译命令为colcon build，寻找路径下的所有包的cmakelists文件进行编译

编译完成后通过install/setup.bash将包配置临时到终端环境中

然后使用ros2 run [新建package名称] [新建节点名称]即可运行