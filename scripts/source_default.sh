#!/usr/bin/env bash
# MODE: FastDDS default (UDP loopback) — baseline
# Usage: source scripts/source_default.sh

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=_ros_env.bash
source "${SCRIPT_DIR}/_ros_env.bash"

export RMW_IMPLEMENTATION=rmw_fastrtps_cpp
export ROS_LOCALHOST_ONLY=1
export ROS_DOMAIN_ID=0
unset FASTRTPS_DEFAULT_PROFILES_FILE CYCLONEDDS_URI

echo "[MODE] FastDDS DEFAULT (UDP loopback)"
echo "  RMW_IMPLEMENTATION        = $RMW_IMPLEMENTATION"
echo "  ROS_LOCALHOST_ONLY        = $ROS_LOCALHOST_ONLY"
echo "  FASTRTPS_DEFAULT_PROFILES = (none)"
