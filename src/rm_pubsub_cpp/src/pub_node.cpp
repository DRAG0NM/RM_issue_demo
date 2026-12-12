#include <chrono>
#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/int32.hpp"

// 方案 1：create_wall_timer，物理时钟事件驱动（考核主提交节点）。
class WallTimerPublisher : public rclcpp::Node
{
public:
  WallTimerPublisher()
  : Node("int_publisher")
  {
    publisher_ = this->create_publisher<std_msgs::msg::Int32>("/a", 10);
    timer_ = this->create_wall_timer(
      std::chrono::milliseconds(100),
      std::bind(&WallTimerPublisher::timer_callback, this));
    RCLCPP_INFO(
      this->get_logger(),
      "int_publisher started: publishing Int32 1 on /a every 100 ms (10 Hz, create_wall_timer)");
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
  rclcpp::spin(std::make_shared<WallTimerPublisher>());
  rclcpp::shutdown();
  return 0;
}
