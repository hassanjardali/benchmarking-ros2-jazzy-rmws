#!/usr/bin/env bash
# MODE: FastDDS + SHM — racing profile (config/fastdds_shm_racing.xml)
# Usage: source scripts/source_shm_racing.sh

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=_ros_env.bash
source "${SCRIPT_DIR}/_ros_env.bash"

bench_apply_shm_sysctl

export RMW_IMPLEMENTATION=rmw_fastrtps_cpp
export ROS_LOCALHOST_ONLY=1
export ROS_DOMAIN_ID=0
export FASTRTPS_DEFAULT_PROFILES_FILE="${BENCH_CONFIG}/fastdds_shm_racing.xml"
unset CYCLONEDDS_URI

echo "[MODE] FastDDS SHM (racing profile)"
echo "  FASTRTPS_DEFAULT_PROFILES = $FASTRTPS_DEFAULT_PROFILES_FILE"
