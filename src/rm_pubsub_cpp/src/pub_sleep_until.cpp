#include <atomic>
#include <chrono>
#include <memory>
#include <thread>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/int32.hpp"

// 方案 4：主线程 spin，独立线程用 steady_clock 累加 100 ms + sleep_until 绝对时刻唤醒。
class SleepUntilPublisher : public rclcpp::Node
{
public:
  SleepUntilPublisher()
  : Node("int_publisher_sleep_until")
  {
    publisher_ = this->create_publisher<std_msgs::msg::Int32>("/a", 10);
    worker_ = std::thread(&SleepUntilPublisher::publish_loop, this);
    RCLCPP_INFO(
      this->get_logger(),
      "int_publisher_sleep_until started: publishing Int32 1 on /a at 10 Hz (steady_clock + sleep_until)");
  }

  ~SleepUntilPublisher() override
  {
    running_ = false;
    if (worker_.joinable()) {
      worker_.join();
    }
  }

private:
  void publish_loop()
  {
    const std::chrono::milliseconds period(100);
    auto next_wakeup = std::chrono::steady_clock::now();
    while (running_ && rclcpp::ok()) {
      publish_once();
      next_wakeup += period;
      std::this_thread::sleep_until(next_wakeup);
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
  rclcpp::spin(std::make_shared<SleepUntilPublisher>());
  rclcpp::shutdown();
  return 0;
}
