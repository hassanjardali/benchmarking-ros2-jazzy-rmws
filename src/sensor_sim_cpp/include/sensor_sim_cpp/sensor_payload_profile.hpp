#ifndef SENSOR_SIM_CPP__SENSOR_PAYLOAD_PROFILE_HPP_
#define SENSOR_SIM_CPP__SENSOR_PAYLOAD_PROFILE_HPP_

#include <cstdint>

namespace sensor_sim_cpp
{

/** Must stay in sync with scripts/simulate_sensors.py (sensor_msgs path). */

inline constexpr std::uint32_t kNumLidars = 3U;
inline constexpr std::uint32_t kNumCameras = 6U;

inline constexpr std::uint32_t kPointCloudHeight = 1U;
inline constexpr std::uint32_t kPointCloudWidth = 131072U;
inline constexpr std::uint32_t kPointCloudPointStep = 16U;

inline constexpr std::uint32_t kImageWidth = 1920U;
inline constexpr std::uint32_t kImageHeight = 548U;
inline constexpr std::uint32_t kImageChannels = 3U;

inline constexpr std::uint64_t point_cloud_data_bytes()
{
  return static_cast<std::uint64_t>(kPointCloudWidth) * kPointCloudPointStep;
}

inline constexpr std::uint64_t image_data_bytes()
{
  return static_cast<std::uint64_t>(kImageWidth) * kImageHeight * kImageChannels;
}

/** Wall timer periods (same for all simulator variants). */
inline constexpr int kLidarTimerMs = 33;
inline constexpr int kCameraTimerMs = 100;

}  // namespace sensor_sim_cpp

#endif  // SENSOR_SIM_CPP__SENSOR_PAYLOAD_PROFILE_HPP_
