// sensor_subscriber.cpp
// =====================
// Subscribes to all 6 cameras + 3 LiDARs published by sensor_publisher.
// Measures end-to-end latency: header.stamp → callback entry.
// Prints per-topic stats every 5 seconds: avg / min / max / p95 / drop rate.
//
// MUST run in a separate process from sensor_publisher.
// Both processes must be launched with the same sourced transport env.
//
// Run:  ros2 run rmw_benchmark sensor_subscriber

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <map>
#include <memory>
#include <numeric>
#include <string>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/image.hpp"
#include "sensor_msgs/msg/point_cloud2.hpp"
#include "sensor_sim_cpp/sensor_payload_profile.hpp"

using namespace std::chrono_literals;
using Image       = sensor_msgs::msg::Image;
using PointCloud2 = sensor_msgs::msg::PointCloud2;

// ---- Per-topic stats accumulator -------------------------------------------
struct TopicStats {
  std::string  name;
  std::vector<double> latencies_us;   // rolling window, last 200 samples
  std::atomic<uint64_t> msg_count{0};
  std::atomic<uint64_t> last_seq{0};  // detect drops via frame_id sequence
  rclcpp::Time last_stamp{0, 0, RCL_ROS_TIME};

  explicit TopicStats(const std::string & n) : name(n) {}

  void record(const rclcpp::Time & stamp, const rclcpp::Clock::SharedPtr & clock)
  {
    auto recv_ns  = clock->now().nanoseconds();
    auto stamp_ns = stamp.nanoseconds();
    double lat_us = static_cast<double>(recv_ns - stamp_ns) / 1000.0;

    // Guard against clock issues (negative or absurd latency)
    if (lat_us > 0.0 && lat_us < 1e9) {
      latencies_us.push_back(lat_us);
      if (latencies_us.size() > 200) {
        latencies_us.erase(latencies_us.begin());
      }
    }
    ++msg_count;
    last_stamp = stamp;
  }

  void print() const
  {
    if (latencies_us.size() < 5) {
      RCLCPP_INFO(rclcpp::get_logger("stats"), "  %-40s  (waiting for data...)", name.c_str());
      return;
    }

    auto sorted = latencies_us;
    std::sort(sorted.begin(), sorted.end());

    double avg = std::accumulate(sorted.begin(), sorted.end(), 0.0) / sorted.size();
    double mn  = sorted.front();
    double mx  = sorted.back();
    double p95 = sorted[static_cast<size_t>(sorted.size() * 0.95)];
    double p99 = sorted[static_cast<size_t>(sorted.size() * 0.99)];

    // Color codes for terminal output
    auto color = [](double us) -> const char * {
      if (us < 200)   return "\033[92m";   // green
      if (us < 1000)  return "\033[93m";   // yellow
      return "\033[91m";                    // red
    };
    const char * rst = "\033[0m";

    fprintf(stdout,
      "  %-38s  avg=%s%6.0fus%s  p95=%s%6.0fus%s  p99=%s%6.0fus%s"
      "  min=%5.0fus  max=%6.0fus  n=%zu\n",
      name.c_str(),
      color(avg), avg, rst,
      color(p95), p95, rst,
      color(p99), p99, rst,
      mn, mx,
      latencies_us.size());
  }
};

// ---- BenchmarkSubscriber node ----------------------------------------------
class BenchmarkSubscriber : public rclcpp::Node
{
public:
  BenchmarkSubscriber()
  : Node("sensor_subscriber")
  {
    clock_ = get_clock();

    auto qos = rclcpp::QoS(1)
      .best_effort()
      .durability_volatile();

    // Register all topics
    for (std::uint32_t i = 1; i <= sensor_sim_cpp::kNumCameras; ++i) {
      std::string topic = "/camera_" + std::to_string(i) + "/image_raw";
      auto & stats = add_topic(topic);

      auto cbg = create_callback_group(rclcpp::CallbackGroupType::MutuallyExclusive);
      rclcpp::SubscriptionOptions opts;
      opts.callback_group = cbg;

      auto sub = create_subscription<Image>(
        topic, qos,
        [this, &stats](const Image::SharedPtr msg) {
          stats.record(rclcpp::Time(msg->header.stamp), clock_);
        },
        opts);
      image_subs_.push_back(sub);
    }

    for (std::uint32_t i = 1; i <= sensor_sim_cpp::kNumLidars; ++i) {
      std::string topic = "/lidar_" + std::to_string(i) + "/points";
      auto & stats = add_topic(topic);

      auto cbg = create_callback_group(rclcpp::CallbackGroupType::MutuallyExclusive);
      rclcpp::SubscriptionOptions opts;
      opts.callback_group = cbg;

      auto sub = create_subscription<PointCloud2>(
        topic, qos,
        [this, &stats](const PointCloud2::SharedPtr msg) {
          stats.record(rclcpp::Time(msg->header.stamp), clock_);
        },
        opts);
      cloud_subs_.push_back(sub);
    }

    // Stats printer timer
    stats_timer_ = create_wall_timer(5s, [this]() { print_stats(); });

    RCLCPP_INFO(get_logger(), "Subscribed to 6 cameras + 3 LiDARs. Stats every 5s.");
    RCLCPP_INFO(get_logger(),
      "Latency = header.stamp age at callback entry (measures serialize + transport + deserialize)");
  }

private:
  TopicStats & add_topic(const std::string & name)
  {
    topic_stats_.emplace_back(std::make_unique<TopicStats>(name));
    return *topic_stats_.back();
  }

  void print_stats()
  {
    fprintf(stdout,
      "\n\033[1m=== Latency Report [%s] ===\033[0m\n"
      "  \033[92mgreen < 200us\033[0m   \033[93myellow < 1ms\033[0m   \033[91mred >= 1ms\033[0m\n"
      "  %-38s  %8s  %8s  %8s  %5s  %7s  %s\n",
      // timestamp
      []() {
        auto t = std::time(nullptr);
        auto tm = *std::localtime(&t);
        static char buf[16];
        std::strftime(buf, sizeof(buf), "%H:%M:%S", &tm);
        return buf;
      }(),
      "topic", "avg", "p95", "p99", "min", "max", "n");

    for (const auto & s : topic_stats_) {
      s->print();
    }
    fflush(stdout);
  }

  rclcpp::Clock::SharedPtr clock_;
  std::vector<std::unique_ptr<TopicStats>> topic_stats_;
  std::vector<rclcpp::Subscription<Image>::SharedPtr>       image_subs_;
  std::vector<rclcpp::Subscription<PointCloud2>::SharedPtr> cloud_subs_;
  rclcpp::TimerBase::SharedPtr stats_timer_;
};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<BenchmarkSubscriber>();

  // 9 threads: one per subscription callback group
  rclcpp::executors::MultiThreadedExecutor executor(
    rclcpp::ExecutorOptions{}, 9);
  executor.add_node(node);
  executor.spin();

  rclcpp::shutdown();
  return 0;
}