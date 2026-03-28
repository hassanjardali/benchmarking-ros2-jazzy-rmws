# Sourced by source_*.sh — not for direct execution.
# Override underlay with: export ROS2_INSTALL=/path/to/ros/install
: "${ROS2_INSTALL:=${HOME}/ros2_jazzy/install}"
[[ -f "${ROS2_INSTALL}/local_setup.bash" ]] && source "${ROS2_INSTALL}/local_setup.bash"

_BENCH_SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BENCH_WS_ROOT="$(cd "${_BENCH_SCRIPT_DIR}/.." && pwd)"
BENCH_CONFIG="${BENCH_WS_ROOT}/config"
export BENCH_WS_ROOT BENCH_CONFIG

[[ -f "${BENCH_WS_ROOT}/install/setup.bash" ]] && source "${BENCH_WS_ROOT}/install/setup.bash"

_bench_shm_limits_ok() {
  local max shell
  max=$(sysctl -n kernel.shmmax 2>/dev/null) || return 1
  shell=$(sysctl -n kernel.shmall 2>/dev/null) || return 1
  [[ "$max" -ge 8589934592 && "$shell" -ge 2097152 ]]
}

bench_apply_shm_sysctl() {
  _bench_shm_limits_ok && return 0
  sudo sysctl -w kernel.shmmax=8589934592 kernel.shmall=2097152 >/dev/null 2>&1
}
