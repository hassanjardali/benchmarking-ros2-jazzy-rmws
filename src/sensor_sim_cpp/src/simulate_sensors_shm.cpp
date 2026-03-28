#include <rclcpp/rclcpp.hpp>
#include <shm_msgs/msg/image8m.hpp>
#include <shm_msgs/msg/point_cloud2m.hpp>
#include <sensor_sim_cpp/sensor_payload_profile.hpp>
#include <chrono>
#include <cinttypes>
#include <cstring>
#include <thread>
#include <vector>
#include <memory>
#include <string>

using namespace std::chrono_literals;

using ShmImage      = shm_msgs::msg::Image8m;
using ShmPointCloud = shm_msgs::msg::PointCloud2m;

inline void set_shm_str(shm_msgs::msg::String & shm_str, const std::string & s)
{
  std::memcpy(shm_str.data.data(), s.data(), s.size());
  shm_str.size = static_cast<uint8_t>(s.size());
}

class SensorSimShmNode : public rclcpp::Node
{
public:
  SensorSimShmNode() : Node("sensor_simulator_shm")
  {
    static_assert(
      ShmImage::DATA_MAX_SIZE >= sensor_sim_cpp::image_data_bytes(), "Image8m too small");
    static_assert(
      ShmPointCloud::DATA_MAX_SIZE >= sensor_sim_cpp::point_cloud_data_bytes(),
      "PointCloud2m too small");

    std::string rmw = rmw_get_implementation_identifier();
    RCLCPP_INFO(get_logger(),
      "SHM-msg publisher — same logical payload as sensor_msgs sim  [RMW: %s]", rmw.c_str());
    RCLCPP_INFO(get_logger(),
      "Logical payload: image data=%" PRIu64 " B (%ux%u rgb8), "
      "pointcloud data=%" PRIu64 " B (%u pts × %u B/pt); lidars %d ms, cameras %d ms. "
      "Wire/CDR size may differ from sensor_msgs — use simulate_sensors+subscribers for RMW-only compares.",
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
      auto pub = create_publisher<ShmPointCloud>(topic, qos);
      pc_pubs_.push_back(pub);

      std::string frame_id = "lidar_" + std::to_string(i + 1) + "_link";
      auto timer = create_wall_timer(
        std::chrono::milliseconds(sensor_sim_cpp::kLidarTimerMs),
        [this, pub, frame_id]() {
          publish_pointcloud(pub, frame_id);
        });
      timers_.push_back(timer);
      std::this_thread::sleep_for(10ms);
    }

    for (std::uint32_t i = 0; i < sensor_sim_cpp::kNumCameras; ++i) {
      auto topic = "/camera_" + std::to_string(i + 1) + "/image_raw";
      auto pub = create_publisher<ShmImage>(topic, qos);
      img_pubs_.push_back(pub);

      bool loaned = pub->can_loan_messages();
      RCLCPP_INFO(get_logger(), "  %s -> %s",
        topic.c_str(), loaned ? "zero-copy (loaned)" : "regular publish");

      std::string frame_id = "camera_" + std::to_string(i + 1) + "_link";
      auto timer = create_wall_timer(
        std::chrono::milliseconds(sensor_sim_cpp::kCameraTimerMs),
        [this, pub, frame_id]() {
          publish_image(pub, frame_id);
        });
      timers_.push_back(timer);
      std::this_thread::sleep_for(10ms);
    }

    RCLCPP_INFO(get_logger(), "Publishing asynchronously...");
  }

private:
  static constexpr std::uint32_t IMG_STEP =
    sensor_sim_cpp::kImageWidth * sensor_sim_cpp::kImageChannels;
  static constexpr std::uint32_t PC_ROW_STEP =
    sensor_sim_cpp::kPointCloudWidth * sensor_sim_cpp::kPointCloudPointStep;

  void publish_image(
    rclcpp::Publisher<ShmImage>::SharedPtr pub,
    const std::string & frame_id)
  {
    if (!pub->can_loan_messages()) {
      auto msg = ShmImage();
      fill_image(msg, frame_id);
      pub->publish(msg);
      return;
    }

    auto loaned = pub->borrow_loaned_message();
    fill_image(loaned.get(), frame_id);
    pub->publish(std::move(loaned));
  }

  void publish_pointcloud(
    rclcpp::Publisher<ShmPointCloud>::SharedPtr pub,
    const std::string & frame_id)
  {
    if (!pub->can_loan_messages()) {
      auto msg = ShmPointCloud();
      fill_pointcloud(msg, frame_id);
      pub->publish(msg);
      return;
    }

    auto loaned = pub->borrow_loaned_message();
    fill_pointcloud(loaned.get(), frame_id);
    pub->publish(std::move(loaned));
  }

  void fill_image(ShmImage & msg, const std::string & frame_id)
  {
    msg.header.stamp = now();
    set_shm_str(msg.header.frame_id, frame_id);
    msg.height = sensor_sim_cpp::kImageHeight;
    msg.width = sensor_sim_cpp::kImageWidth;
    set_shm_str(msg.encoding, "rgb8");
    msg.is_bigendian = 0;
    msg.step = IMG_STEP;
  }

  void fill_pointcloud(ShmPointCloud & msg, const std::string & frame_id)
  {
    msg.header.stamp = now();
    set_shm_str(msg.header.frame_id, frame_id);
    msg.height = sensor_sim_cpp::kPointCloudHeight;
    msg.width = sensor_sim_cpp::kPointCloudWidth;
    msg.is_bigendian = false;
    msg.is_dense = true;
    msg.point_step = sensor_sim_cpp::kPointCloudPointStep;
    msg.row_step = PC_ROW_STEP;

    shm_msgs::msg::PointField f;
    f.count = 1;
    f.datatype = 7;  // FLOAT32

    set_shm_str(f.name, "x"); f.offset = 0;  msg.fields[0] = f;
    set_shm_str(f.name, "y"); f.offset = 4;  msg.fields[1] = f;
    set_shm_str(f.name, "z"); f.offset = 8;  msg.fields[2] = f;
    set_shm_str(f.name, "intensity"); f.offset = 12; msg.fields[3] = f;
    msg.fields_size = 4;
  }

  std::vector<rclcpp::Publisher<ShmPointCloud>::SharedPtr> pc_pubs_;
  std::vector<rclcpp::Publisher<ShmImage>::SharedPtr> img_pubs_;
  std::vector<rclcpp::TimerBase::SharedPtr> timers_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<SensorSimShmNode>());
  rclcpp::shutdown();
  return 0;
}
