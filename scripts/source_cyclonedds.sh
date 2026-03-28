#!/usr/bin/env bash
# MODE: CycloneDDS default (UDP loopback)
# Usage: source scripts/source_cyclonedds.sh

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=_ros_env.bash
source "${SCRIPT_DIR}/_ros_env.bash"

export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp
export ROS_LOCALHOST_ONLY=1
export ROS_DOMAIN_ID=0
export CYCLONEDDS_URI="file://${BENCH_CONFIG}/cyclonedds.xml"
unset FASTRTPS_DEFAULT_PROFILES_FILE

echo "[MODE] CycloneDDS DEFAULT (UDP loopback)"
echo "  RMW_IMPLEMENTATION = $RMW_IMPLEMENTATION"
echo "  ROS_LOCALHOST_ONLY = $ROS_LOCALHOST_ONLY"
echo "  CYCLONEDDS_URI     = $CYCLONEDDS_URI"
