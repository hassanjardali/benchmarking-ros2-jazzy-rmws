#include <algorithm>
#include <atomic>
#include <chrono>
#include <memory>
#include <numeric>
#include <cstdint>
#include <string>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include "shm_msgs/msg/image8m.hpp"
#include "shm_msgs/msg/point_cloud2m.hpp"
#include "sensor_sim_cpp/sensor_payload_profile.hpp"

using namespace std::chrono_literals;
using ShmImage      = shm_msgs::msg::Image8m;
using ShmPointCloud = shm_msgs::msg::PointCloud2m;

struct TopicStats {
  std::string  name;
  std::vector<double> latencies_us;
  std::atomic<uint64_t> msg_count{0};
  rclcpp::Time last_stamp{0, 0, RCL_ROS_TIME};

  explicit TopicStats(const std::string & n) : name(n) {}

  void record(const rclcpp::Time & stamp, const rclcpp::Clock::SharedPtr & clock)
  {
    auto recv_ns  = clock->now().nanoseconds();
    auto stamp_ns = stamp.nanoseconds();
    double lat_us = static_cast<double>(recv_ns - stamp_ns) / 1000.0;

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

    auto color = [](double us) -> const char * {
      if (us < 200)   return "\033[92m";
      if (us < 1000)  return "\033[93m";
      return "\033[91m";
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

class BenchmarkSubscriberShm : public rclcpp::Node
{
public:
  BenchmarkSubscriberShm()
  : Node("sensor_subscriber_shm")
  {
    clock_ = get_clock();
    rmw_ = rmw_get_implementation_identifier();

    auto qos = rclcpp::QoS(1)
      .best_effort()
      .durability_volatile();

    for (std::uint32_t i = 1; i <= sensor_sim_cpp::kNumCameras; ++i) {
      std::string topic = "/camera_" + std::to_string(i) + "/image_raw";
      auto & stats = add_topic(topic);

      auto cbg = create_callback_group(rclcpp::CallbackGroupType::MutuallyExclusive);
      rclcpp::SubscriptionOptions opts;
      opts.callback_group = cbg;

      auto sub = create_subscription<ShmImage>(
        topic, qos,
        [this, &stats](const ShmImage::SharedPtr msg) {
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

      auto sub = create_subscription<ShmPointCloud>(
        topic, qos,
        [this, &stats](const ShmPointCloud::SharedPtr msg) {
          stats.record(rclcpp::Time(msg->header.stamp), clock_);
        },
        opts);
      cloud_subs_.push_back(sub);
    }

    stats_timer_ = create_wall_timer(5s, [this]() { print_stats(); });

    RCLCPP_INFO(get_logger(),
      "SHM subscriber — %u cameras + %u LiDARs  [RMW: %s]  Stats every 5s.",
      sensor_sim_cpp::kNumCameras, sensor_sim_cpp::kNumLidars, rmw_.c_str());
    RCLCPP_INFO(get_logger(),
      "Latency = header.stamp age at callback entry");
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
      "\n\033[1m=== SHM Latency Report [%s]  RMW: %s ===\033[0m\n"
      "  \033[92mgreen < 200us\033[0m   \033[93myellow < 1ms\033[0m   \033[91mred >= 1ms\033[0m\n"
      "  %-38s  %8s  %8s  %8s  %5s  %7s  %s\n",
      []() {
        auto t = std::time(nullptr);
        auto tm = *std::localtime(&t);
        static char buf[16];
        std::strftime(buf, sizeof(buf), "%H:%M:%S", &tm);
        return buf;
      }(),
      rmw_.c_str(),
      "topic", "avg", "p95", "p99", "min", "max", "n");

    for (const auto & s : topic_stats_) {
      s->print();
    }
    fflush(stdout);
  }

  std::string rmw_;
  rclcpp::Clock::SharedPtr clock_;
  std::vector<std::unique_ptr<TopicStats>> topic_stats_;
  std::vector<rclcpp::Subscription<ShmImage>::SharedPtr>      image_subs_;
  std::vector<rclcpp::Subscription<ShmPointCloud>::SharedPtr> cloud_subs_;
  rclcpp::TimerBase::SharedPtr stats_timer_;
};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<BenchmarkSubscriberShm>();

  rclcpp::executors::MultiThreadedExecutor executor(
    rclcpp::ExecutorOptions{}, 9);
  executor.add_node(node);
  executor.spin();

  rclcpp::shutdown();
  return 0;
}
