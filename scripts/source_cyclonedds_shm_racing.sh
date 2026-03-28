#!/usr/bin/env bash
# MODE: CycloneDDS + SHM (iceoryx) — racing profile (config/cyclonedds_shm_racing.xml)
# Usage: source scripts/source_cyclonedds_shm_racing.sh

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=_ros_env.bash
source "${SCRIPT_DIR}/_ros_env.bash"

bench_apply_shm_sysctl

export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp
export ROS_LOCALHOST_ONLY=1
export ROS_DOMAIN_ID=0
export CYCLONEDDS_URI="file://${BENCH_CONFIG}/cyclonedds_shm_racing.xml"
unset FASTRTPS_DEFAULT_PROFILES_FILE

echo "[MODE] CycloneDDS SHM (iceoryx, racing profile)"
echo "  RMW_IMPLEMENTATION = $RMW_IMPLEMENTATION"
echo "  ROS_LOCALHOST_ONLY = $ROS_LOCALHOST_ONLY"
echo "  CYCLONEDDS_URI     = $CYCLONEDDS_URI"
echo "  kernel.shmmax      = 8 GB (if sysctl applied)"
echo ""
echo "  NOTE: iceoryx RouDi daemon must be running:"
echo "    iox-roudi -c ${BENCH_CONFIG}/iox_roudi_config.toml"
