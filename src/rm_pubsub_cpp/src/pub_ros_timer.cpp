#include <chrono>
#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/int32.hpp"

// 方案 2：create_timer 使用节点时钟（RCL_ROS_TIME），use_sim_time 为 true 时跟随 /clock。
class RosTimerPublisher : public rclcpp::Node
{
public:
  RosTimerPublisher()
  : Node("int_publisher_ros_timer")
  {
    publisher_ = this->create_publisher<std_msgs::msg::Int32>("/a", 10);

    // Node::create_timer 由节点时钟驱动；节点时钟类型是 RCL_ROS_TIME，
    // use_sim_time=false 时用系统时间，use_sim_time=true 时用 /clock 的仿真时间。
    timer_ = this->create_timer(
      std::chrono::milliseconds(100),
      std::bind(&RosTimerPublisher::timer_callback, this));

    RCLCPP_INFO(
      this->get_logger(),
      "int_publisher_ros_timer started: publishing Int32 1 on /a every 100 ms (10 Hz, create_timer + RCL_ROS_TIME)");
  }

private:
  void timer_callback()
  {
    std_msgs::msg::Int32 msg;
    msg.data = 1;
    publisher_->publish(msg);
    RCLCPP_INFO(this->get_logger(), "Publishing: %d", msg.data);
  }

  rclcpp::Publisher<std_msgs::msg::Int32>::SharedPtr publisher_;
  rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<RosTimerPublisher>());
  rclcpp::shutdown();
  return 0;
}
