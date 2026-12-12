#include <atomic>
#include <chrono>
#include <memory>
#include <thread>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/int32.hpp"

// 方案 3：主线程 spin，独立线程用 rclcpp::WallRate(10.0) + rate.sleep()。
class WallRatePublisher : public rclcpp::Node
{
public:
  WallRatePublisher()
  : Node("int_publisher_wall_rate")
  {
    publisher_ = this->create_publisher<std_msgs::msg::Int32>("/a", 10);
    worker_ = std::thread(&WallRatePublisher::publish_loop, this);
    RCLCPP_INFO(
      this->get_logger(),
      "int_publisher_wall_rate started: publishing Int32 1 on /a at 10 Hz (WallRate::sleep in a worker thread)");
  }

  ~WallRatePublisher() override
  {
    running_ = false;
    if (worker_.joinable()) {
      worker_.join();
    }
  }

private:
  void publish_loop()
  {
    rclcpp::WallRate rate(10.0);
    while (running_ && rclcpp::ok()) {
      publish_once();
      rate.sleep();
    }
  }

  void publish_once()
  {
    std_msgs::msg::Int32 msg;
    msg.data = 1;
    publisher_->publish(msg);
    RCLCPP_INFO(this->get_logger(), "Publishing: %d", msg.data);
  }

  rclcpp::Publisher<std_msgs::msg::Int32>::SharedPtr publisher_;
  std::thread worker_;
  std::atomic<bool> running_{true};
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<WallRatePublisher>());
  rclcpp::shutdown();
  return 0;
}
