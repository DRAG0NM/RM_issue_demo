# rm_pubsub_cpp · ROS 2 Jazzy C++ 10 Hz Pub/Sub

> **考核速览（快速直达）**
> - **核心实现**：[pub_node.cpp](src/rm_pubsub_cpp/src/pub_node.cpp)（10 Hz 发布 `Int32(1)` 到 `/a`）+ [sub_node.cpp](src/rm_pubsub_cpp/src/sub_node.cpp)（订阅 `/a` 打印内容并实时统计 `dt` 间隔）
> - **运行环境**：Ubuntu 24.04 + ROS 2 Jazzy (`ament_cmake`, C++17, `rclcpp`, `std_msgs`)

在基础考核之外，本仓库额外补齐了 **5 种不同的 10 Hz 定时实现** 与 **订阅端相邻消息间隔（`dt`）实测**，方便直接对照事件驱动、仿真时钟适配、独立工作线程与 POSIX 绝对定时的精度差异。

## 运行效果（双终端同时运行实测）

左终端运行 `pub_node`（10 Hz 发布 `Int32(1)` 到 `/a`），右终端运行 `sub_node`（实时接收并打印 `dt` 间隔）：

<img src="assets/demo-pubsub.jpg" alt="双终端同时运行 pub_node 与 sub_node 实测截图" width="100%" />

---

## 1. 源码直达索引

| 文件 | 角色 / 实现方案 |
| :--- | :--- |
| [pub_node.cpp](src/rm_pubsub_cpp/src/pub_node.cpp) | **主提交节点** · `create_wall_timer` |
| [pub_ros_timer.cpp](src/rm_pubsub_cpp/src/pub_ros_timer.cpp) | `create_timer`（`RCL_ROS_TIME`） |
| [pub_wall_rate.cpp](src/rm_pubsub_cpp/src/pub_wall_rate.cpp) | `rclcpp::WallRate(10.0)` |
| [pub_sleep_until.cpp](src/rm_pubsub_cpp/src/pub_sleep_until.cpp) | `steady_clock` + `sleep_until` |
| [pub_nanosleep.cpp](src/rm_pubsub_cpp/src/pub_nanosleep.cpp) | `clock_nanosleep(TIMER_ABSTIME)` |
| [sub_node.cpp](src/rm_pubsub_cpp/src/sub_node.cpp) | **订阅节点** · `int_subscriber` |
| [CMakeLists.txt](src/rm_pubsub_cpp/CMakeLists.txt) / [package.xml](src/rm_pubsub_cpp/package.xml) | 构建与包清单（`-Wall -Wextra -Wpedantic`，C++17，注册全部 6 个目标） |

---

## 2. 5 种 10 Hz 方案实测对比（WSL 2 Ubuntu 24.04 + ROS 2 Jazzy）

在同一台环境中使用 `sub_node` 连续采集 21 条消息（含首条 `(first)` 与后续 20 次 `dt` 间隔），5 组实测均稳定收敛在 10 Hz（100 ms）：

| 可执行文件 | 节点名 | 定时机制 | 实测样本 | `dt` 均值 | `dt` 波动范围 |
| :--- | :--- | :--- | :---: | :---: | :---: |
| `pub_node` | `int_publisher` | `create_wall_timer(100ms)` | 21 条 | **99.99 ms** | 99.80 ~ 100.17 ms |
| `pub_ros_timer` | `int_publisher_ros_timer` | `create_timer(100ms)` | 21 条 | **100.00 ms** | 99.64 ~ 100.21 ms |
| `pub_wall_rate` | `int_publisher_wall_rate` | `WallRate(10.0)` 子线程 | 21 条 | **100.14 ms** | 95.74 ~ 104.56 ms |
| `pub_sleep_until` | `int_publisher_sleep_until` | `steady_clock::sleep_until` | 21 条 | **100.02 ms** | 95.05 ~ 104.79 ms |
| `pub_nanosleep` | `int_publisher_nanosleep` | `clock_nanosleep(TIMER_ABSTIME)` | 21 条 | **100.02 ms** | 96.08 ~ 103.21 ms |

**一些关键设计**：
1. **时间对齐 vs `sleep_for`**：5 种方案均按绝对时间对齐（扣除发布与日志耗时），避免 `sleep_for(100ms)` 因执行耗时叠加造成的频率漂移。
2. **`create_wall_timer` vs `create_timer`**：前者锁定 `RCL_STEADY_TIME`；后者使用节点 `RCL_ROS_TIME`，在 Gazebo 仿真或 `ros2 bag play --clock` 下可随仿真时钟同步暂停或倍速。
3. **线程安全和退出设计**：三种子线程写法（`WallRate` / `sleep_until` / `clock_nanosleep`）均保留主线程 `rclcpp::spin()`，通过原子标志 `running_` 在析构中安全 `join()` 回收线程。

---

## 3. 编译与双终端运行

在仓库根目录（含 `src/rm_pubsub_cpp`）编译：

```bash
source /opt/ros/jazzy/setup.bash
colcon build
```

开两个终端分别加载工作区并运行：

```bash
# 终端 A：启动主发布节点（也可替换为 pub_ros_timer / pub_wall_rate / pub_sleep_until / pub_nanosleep）
source /opt/ros/jazzy/setup.bash
source install/setup.bash
ros2 run rm_pubsub_cpp pub_node
```

```bash
# 终端 B：启动订阅节点
source /opt/ros/jazzy/setup.bash
source install/setup.bash
ros2 run rm_pubsub_cpp sub_node
```

订阅端终端预期输出：

```text
[INFO] [...] [int_subscriber]: int_subscriber started: listening on /a
[INFO] [...] [int_subscriber]: Received: 1 (first)
[INFO] [...] [int_subscriber]: Received: 1 (dt: 99.92 ms)
[INFO] [...] [int_subscriber]: Received: 1 (dt: 100.04 ms)
```

---

## 4. 仓库结构

```text
.
├── README.md
├── .gitignore
├── assets
│   └── demo-pubsub.jpg
└── src
    └── rm_pubsub_cpp
        ├── CMakeLists.txt
        ├── package.xml
        └── src
            ├── pub_node.cpp
            ├── pub_ros_timer.cpp
            ├── pub_wall_rate.cpp
            ├── pub_sleep_until.cpp
            ├── pub_nanosleep.cpp
            └── sub_node.cpp
```
