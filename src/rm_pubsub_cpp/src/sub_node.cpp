#include <chrono>
#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/int32.hpp"

// 订阅 /a，用 steady_clock 统计相邻两条消息的间隔。
class IntSubscriber : public rclcpp::Node
{
public:
  IntSubscriber()
  : Node("int_subscriber")
  {
    subscription_ = this->create_subscription<std_msgs::msg::Int32>(
      "/a", 10,
      std::bind(&IntSubscriber::topic_callback, this, std::placeholders::_1));
    RCLCPP_INFO(this->get_logger(), "int_subscriber started: listening on /a");
  }

private:
  void topic_callback(const std_msgs::msg::Int32::SharedPtr msg)
  {
    const auto now = std::chrono::steady_clock::now();

    if (!has_previous_) {
      has_previous_ = true;
      previous_ = now;
      RCLCPP_INFO(this->get_logger(), "Received: %d (first)", msg->data);
      return;
    }

    const double dt_ms = std::chrono::duration<double, std::milli>(now - previous_).count();
    previous_ = now;
    RCLCPP_INFO(this->get_logger(), "Received: %d (dt: %.2f ms)", msg->data, dt_ms);
  }

  rclcpp::Subscription<std_msgs::msg::Int32>::SharedPtr subscription_;
  std::chrono::steady_clock::time_point previous_;
  bool has_previous_{false};
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<IntSubscriber>());
  rclcpp::shutdown();
  return 0;
}
