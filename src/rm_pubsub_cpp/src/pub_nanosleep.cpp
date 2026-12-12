#include <cerrno>
#include <cstring>
#include <atomic>
#include <memory>
#include <thread>

#include <time.h>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/int32.hpp"

// 方案 5：主线程 spin，独立线程用 clock_gettime(CLOCK_MONOTONIC) +
// clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME) 绝对时刻睡眠。
class NanoSleepPublisher : public rclcpp::Node
{
public:
  NanoSleepPublisher()
  : Node("int_publisher_nanosleep")
  {
    publisher_ = this->create_publisher<std_msgs::msg::Int32>("/a", 10);
    worker_ = std::thread(&NanoSleepPublisher::publish_loop, this);
    RCLCPP_INFO(
      this->get_logger(),
      "int_publisher_nanosleep started: publishing Int32 1 on /a at 10 Hz (clock_nanosleep TIMER_ABSTIME)");
  }

  ~NanoSleepPublisher() override
  {
    running_ = false;
    if (worker_.joinable()) {
      worker_.join();
    }
  }

private:
  static void add_milliseconds(timespec & ts, long milliseconds)
  {
    ts.tv_nsec += milliseconds * 1000000L;
    while (ts.tv_nsec >= 1000000000L) {
      ts.tv_nsec -= 1000000000L;
      ++ts.tv_sec;
    }
  }

  void publish_loop()
  {
    timespec next{};
    if (clock_gettime(CLOCK_MONOTONIC, &next) != 0) {
      RCLCPP_ERROR(this->get_logger(), "clock_gettime failed: %s", std::strerror(errno));
      return;
    }

    while (running_ && rclcpp::ok()) {
      publish_once();

      add_milliseconds(next, 100);

      int rc = 0;
      do {
        rc = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, nullptr);
      } while (rc == EINTR);
      if (rc != 0) {
        RCLCPP_ERROR(this->get_logger(), "clock_nanosleep failed: %s", std::strerror(rc));
        return;
      }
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
  rclcpp::spin(std::make_shared<NanoSleepPublisher>());
  rclcpp::shutdown();
  return 0;
}
