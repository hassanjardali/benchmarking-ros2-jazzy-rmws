#!/usr/bin/env bash
# MODE: Eclipse iceoryx (rmw_iceoryx_cpp)
# Usage: source scripts/source_iceoryx.sh
#
# Start RouDi before nodes: iox-roudi -c config/iox_roudi_config.toml

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=_ros_env.bash
source "${SCRIPT_DIR}/_ros_env.bash"

export RMW_IMPLEMENTATION=rmw_iceoryx_cpp
export ROS_LOCALHOST_ONLY=1
export ROS_DOMAIN_ID=0
export IOX_ROUDI_CONFIG="${BENCH_CONFIG}/iox_roudi_config.toml"
unset FASTRTPS_DEFAULT_PROFILES_FILE CYCLONEDDS_URI

echo "[MODE] Eclipse iceoryx (rmw_iceoryx_cpp)"
echo "  RMW_IMPLEMENTATION = $RMW_IMPLEMENTATION"
echo "  ROS_LOCALHOST_ONLY = $ROS_LOCALHOST_ONLY"
echo "  IOX_ROUDI_CONFIG   = $IOX_ROUDI_CONFIG"
echo ""
echo "  Make sure RouDi is running:"
echo "    iox-roudi -c $IOX_ROUDI_CONFIG"
