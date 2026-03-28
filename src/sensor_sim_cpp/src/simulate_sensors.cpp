#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <sensor_msgs/msg/point_cloud2.hpp>
#include <sensor_msgs/msg/point_field.hpp>
#include <sensor_sim_cpp/sensor_payload_profile.hpp>
#include <chrono>
#include <cinttypes>
#include <thread>
#include <vector>
#include <memory>
#include <string>

using namespace std::chrono_literals;

class SensorSimNode : public rclcpp::Node
{
public:
  SensorSimNode() : Node("sensor_simulator")
  {
    RCLCPP_INFO(get_logger(), "Pre-allocating dummy messages to isolate RMW CPU load...");
    RCLCPP_INFO(get_logger(),
      "Payload profile (sensor_msgs): image data=%" PRIu64 " B (%ux%u rgb8), "
      "pointcloud data=%" PRIu64 " B (%u pts × %u B/pt); "
      "lidars %d ms, cameras %d ms — use this + subscribers for fair RMW transport compares.",
      sensor_sim_cpp::image_data_bytes(),
      sensor_sim_cpp::kImageWidth, sensor_sim_cpp::kImageHeight,
      sensor_sim_cpp::point_cloud_data_bytes(),
      sensor_sim_cpp::kPointCloudWidth, sensor_sim_cpp::kPointCloudPointStep,
      sensor_sim_cpp::kLidarTimerMs, sensor_sim_cpp::kCameraTimerMs);

    auto qos = rclcpp::QoS(1)
      .reliability(rclcpp::ReliabilityPolicy::BestEffort)
      .durability(rclcpp::DurabilityPolicy::Volatile);

    for (std::uint32_t i = 0; i < sensor_sim_cpp::kNumLidars; ++i) {
      auto topic = "/lidar_" + std::to_string(i + 1) + "/points";
      auto pub = create_publisher<sensor_msgs::msg::PointCloud2>(topic, qos);
      auto msg = std::make_shared<sensor_msgs::msg::PointCloud2>(
        create_dummy_pointcloud("lidar_" + std::to_string(i + 1) + "_link"));

      pc_pubs_.push_back(pub);
      pc_msgs_.push_back(msg);

      auto timer = create_wall_timer(
        std::chrono::milliseconds(sensor_sim_cpp::kLidarTimerMs),
        [this, pub, msg]() {
          msg->header.stamp = now();
          pub->publish(*msg);
        });
      timers_.push_back(timer);
      std::this_thread::sleep_for(10ms);
    }

    for (std::uint32_t i = 0; i < sensor_sim_cpp::kNumCameras; ++i) {
      auto topic = "/camera_" + std::to_string(i + 1) + "/image_raw";
      auto pub = create_publisher<sensor_msgs::msg::Image>(topic, qos);
      auto msg = std::make_shared<sensor_msgs::msg::Image>(
        create_dummy_image("camera_" + std::to_string(i + 1) + "_link"));

      img_pubs_.push_back(pub);
      img_msgs_.push_back(msg);

      auto timer = create_wall_timer(
        std::chrono::milliseconds(sensor_sim_cpp::kCameraTimerMs),
        [this, pub, msg]() {
          msg->header.stamp = now();
          pub->publish(*msg);
        });
      timers_.push_back(timer);
      std::this_thread::sleep_for(10ms);
    }

    RCLCPP_INFO(get_logger(), "Publishing asynchronously...");
  }

private:
  sensor_msgs::msg::PointCloud2 create_dummy_pointcloud(const std::string & frame_id)
  {
    sensor_msgs::msg::PointCloud2 msg;
    msg.header.frame_id = frame_id;
    msg.height = sensor_sim_cpp::kPointCloudHeight;
    msg.width = sensor_sim_cpp::kPointCloudWidth;
    msg.is_bigendian = false;
    msg.is_dense = true;

    sensor_msgs::msg::PointField f;
    f.count = 1;
    f.datatype = sensor_msgs::msg::PointField::FLOAT32;

    f.name = "x"; f.offset = 0;  msg.fields.push_back(f);
    f.name = "y"; f.offset = 4;  msg.fields.push_back(f);
    f.name = "z"; f.offset = 8;  msg.fields.push_back(f);
    f.name = "intensity"; f.offset = 12; msg.fields.push_back(f);

    msg.point_step = sensor_sim_cpp::kPointCloudPointStep;
    msg.row_step = msg.point_step * msg.width;
    msg.data.resize(msg.row_step, 0);
    return msg;
  }

  sensor_msgs::msg::Image create_dummy_image(const std::string & frame_id)
  {
    sensor_msgs::msg::Image msg;
    msg.header.frame_id = frame_id;
    msg.height = sensor_sim_cpp::kImageHeight;
    msg.width = sensor_sim_cpp::kImageWidth;
    msg.encoding = "rgb8";
    msg.step = msg.width * sensor_sim_cpp::kImageChannels;
    msg.data.resize(
      static_cast<size_t>(sensor_sim_cpp::image_data_bytes()), 0);
    return msg;
  }

  std::vector<rclcpp::Publisher<sensor_msgs::msg::PointCloud2>::SharedPtr> pc_pubs_;
  std::vector<rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr> img_pubs_;
  std::vector<std::shared_ptr<sensor_msgs::msg::PointCloud2>> pc_msgs_;
  std::vector<std::shared_ptr<sensor_msgs::msg::Image>> img_msgs_;
  std::vector<rclcpp::TimerBase::SharedPtr> timers_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<SensorSimNode>());
  rclcpp::shutdown();
  return 0;
}
