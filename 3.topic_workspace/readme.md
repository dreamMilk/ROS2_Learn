### 1.ros节点的基础运行流程

    rclcpp::init-->创建节点-->rclcpp::spin(节点)-->rclcpp::shutdown

### 2.节点消息机制

    create_publisher-->创建消息-->publish(消息)
    create_subscription-->接收消息

消息的接收需要有回调函数，类似qt的信号槽机制，一般回调函数可以通过lambda表达式定义，或者通过std::bind将任意函数包装为函数对象传入

### 3.定时机制

定时机制常用于消息发送，使用**create_wall_timer**创建定时任务，传入参数有定时间隔和回调函数（定时执行的任务）

