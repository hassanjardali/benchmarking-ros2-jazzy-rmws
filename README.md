# ROS 2 Jazzy RMW benchmarking workspace

Workspace for **comparing ROS 2 middleware transports** on a realistic multi-sensor workload on **localhost** (Jazzy).

## Paths (adjust if your clone lives elsewhere)

```bash
export BENCH_WS="$HOME/repos/benchmarking-ros2-jazzy-rmws"
```

All commands below assume you have set `BENCH_WS` and `cd` into it.

---

## One-time: build the workspace

Run **once** per machine (or after changing `sensor_sim_cpp`):

```bash
cd "$BENCH_WS"
source /opt/ros/jazzy/setup.bash
```

If Jazzy is **not** under `/opt/ros/jazzy`, use your underlay instead, e.g.:

```bash
source "$HOME/ros2_jazzy/install/setup.bash"
```

Then build and source the workspace:

```bash
cd "$BENCH_WS"
colcon build --symlink-install --cmake-args -DCMAKE_BUILD_TYPE=Release
source "$BENCH_WS/install/setup.bash"
```

Faster rebuild (benchmark packages only):

```bash
cd "$BENCH_WS"
colcon build --symlink-install --packages-up-to sensor_sim_cpp shm_msgs --cmake-args -DCMAKE_BUILD_TYPE=Release
source "$BENCH_WS/install/setup.bash"
```

---

## What gets published (sensor_msgs path)

| Stream | Topic | Rate | Payload (`sensor_msgs` `.data`) |
|--------|-------|------|-----------------------------------|
| Lidars | `/lidar_{1..3}/points` | ~30 Hz (33 ms timer) | 131 072 × 16 B = 2 MiB |
| Cameras | `/camera_{1..6}/image_raw` | 10 Hz (100 ms timer) | 1920×548 RGB8 ≈ 3.01 MiB |

Sizes are defined in `src/sensor_sim_cpp/include/sensor_sim_cpp/sensor_payload_profile.hpp`.

---

## How to run a benchmark: three terminals

For every run you use **three terminals**. In **each** terminal you must:

1. `cd "$BENCH_WS"`
2. `source "$BENCH_WS/install/setup.bash"`
3. `source` **exactly one** transport script from the table below (same script in all three terminals for that run).

| Step | Terminal | Command |
|------|----------|---------|
| **P** (publisher) | 1 | `ros2 run sensor_sim_cpp simulate_sensors` |
| **S** (subscriber) | 2 | `ros2 run sensor_sim_cpp subscribers` |
| **M** (monitor, optional) | 3 | `bash "$BENCH_WS/scripts/monitor.sh" 2` |

Stop all three with **Ctrl+C** before starting a new transport mode.

**Fair transport / XML comparison:** always use **`simulate_sensors` + `subscribers`** (sensor_msgs). Only change which `source_*.sh` you use — do not switch to `*_shm` for this experiment.

---

## Copy-paste: Fast DDS **UDP default** (baseline)

**Terminal 1 — publisher**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_default.sh"
ros2 run sensor_sim_cpp simulate_sensors
```

**Terminal 2 — subscriber**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_default.sh"
ros2 run sensor_sim_cpp subscribers
```

**Terminal 3 — monitor (optional)**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_default.sh"
bash "$BENCH_WS/scripts/monitor.sh" 2
```

---

## Copy-paste: Fast DDS **SHM** — `config/fastdds_shm.xml`

**Terminal 1 — publisher**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_shm.sh"
ros2 run sensor_sim_cpp simulate_sensors
```

**Terminal 2 — subscriber**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_shm.sh"
ros2 run sensor_sim_cpp subscribers
```

**Terminal 3 — monitor (optional)**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_shm.sh"
bash "$BENCH_WS/scripts/monitor.sh" 2
```

---

## Copy-paste: Fast DDS **SHM** — `config/fastdds_shm_racing.xml`

Only difference vs above: use `source_shm_racing.sh` instead of `source_shm.sh`.

**Terminal 1 — publisher**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_shm_racing.sh"
ros2 run sensor_sim_cpp simulate_sensors
```

**Terminal 2 — subscriber**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_shm_racing.sh"
ros2 run sensor_sim_cpp subscribers
```

**Terminal 3 — monitor (optional)**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_shm_racing.sh"
bash "$BENCH_WS/scripts/monitor.sh" 2
```

---

## Copy-paste: Cyclone DDS **UDP** (`config/cyclonedds.xml`)

**Terminal 1**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_cyclonedds.sh"
ros2 run sensor_sim_cpp simulate_sensors
```

**Terminal 2**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_cyclonedds.sh"
ros2 run sensor_sim_cpp subscribers
```

**Terminal 3**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_cyclonedds.sh"
bash "$BENCH_WS/scripts/monitor.sh" 2
```

---

## Copy-paste: Cyclone DDS **SHM** / iceoryx (`config/cyclonedds_shm.xml`)

**Start RouDi first** (fourth terminal, leave running):

```bash
cd "$BENCH_WS"
source install/setup.bash 
iox-roudi -c "$BENCH_WS/config/iox_roudi_config.toml"
```

**Terminal 1 — publisher**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_cyclonedds_shm.sh"
ros2 run sensor_sim_cpp simulate_sensors
```

**Terminal 2 — subscriber**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_cyclonedds_shm.sh"
ros2 run sensor_sim_cpp subscribers
```

**Terminal 3 — monitor**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_cyclonedds_shm.sh"
bash "$BENCH_WS/scripts/monitor.sh" 2
```

---

## Copy-paste: Cyclone DDS **SHM** (iceoryx) — racing (`config/cyclonedds_shm_racing.xml`)

Only difference vs above: use `source_cyclonedds_shm_racing.sh` instead of `source_cyclonedds_shm.sh`. RouDi is still required.

**RouDi** (leave running):

```bash
cd "$BENCH_WS"
iox-roudi -c "$BENCH_WS/config/iox_roudi_config.toml"
```

**Terminal 1 — publisher**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_cyclonedds_shm_racing.sh"
ros2 run sensor_sim_cpp simulate_sensors
```

**Terminal 2 — subscriber**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_cyclonedds_shm_racing.sh"
ros2 run sensor_sim_cpp subscribers
```

**Terminal 3 — monitor**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_cyclonedds_shm_racing.sh"
bash "$BENCH_WS/scripts/monitor.sh" 2
```

---

## Copy-paste: `rmw_iceoryx_cpp` (iceoryx as RMW)

**RouDi first:**

```bash
cd "$BENCH_WS"
iox-roudi -c "$BENCH_WS/config/iox_roudi_config.toml"
```

**Terminal 1 / 2 / 3** — same pattern as Cyclone SHM, but:

```bash
source "$BENCH_WS/scripts/source_iceoryx.sh"
```

Then `simulate_sensors`, `subscribers`, and `monitor.sh` as above.

---

## Compare two **Fast DDS XML** profiles fairly

1. Run **Fast DDS SHM baseline** (`source_shm.sh`) with P+S+(M). Record latency / CPU. **Ctrl+C** all.
2. Run **Fast DDS SHM racing** (`source_shm_racing.sh`) with P+S+(M). Record again.

**Fair:** same executables (`simulate_sensors` + `subscribers`), same machine, same workload; only `FASTRTPS_DEFAULT_PROFILES_FILE` changes between scripts.

## Compare two **Cyclone DDS SHM XML** profiles fairly

1. Run **Cyclone SHM baseline** (`source_cyclonedds_shm.sh`) with P+S+(M) and RouDi. Record. **Ctrl+C** all.
2. Run **Cyclone SHM racing** (`source_cyclonedds_shm_racing.sh`) with P+S+(M) and the same RouDi. Record again.

**Fair:** same executables and RouDi config; only `CYCLONEDDS_URI` (baseline vs racing XML) changes between the two scripts.

**Tips:** repeat runs; swap order (racing first, then baseline) to reduce bias; use the same CPU governor and minimal background load.

---

## Compare variable-size vs fixed-size: racing Fast DDS SHM and iceoryx

Use this when you want a **full copy-paste grid**: same **racing** Fast DDS SHM profile (`source_shm_racing.sh`) or **iceoryx** (`source_iceoryx.sh` + RouDi), and you toggle only **`sensor_msgs`** (variable `.data` length) vs **`shm_msgs`** (bounded fixed-layout types).

| # | RMW + preset | Message / types | Publisher | Subscriber |
|---|----------------|-----------------|-----------|------------|
| 1 | Fast DDS SHM **racing** | variable `sensor_msgs` | `simulate_sensors` | `subscribers` |
| 2 | Fast DDS SHM **racing** | fixed `shm_msgs` | `simulate_sensors_shm` | `subscribers_shm` |
| 3 | **iceoryx** + RouDi | variable `sensor_msgs` | `simulate_sensors` | `subscribers` |
| 4 | **iceoryx** + RouDi | fixed `shm_msgs` | `simulate_sensors_shm` | `subscribers_shm` |

**Fair comparisons**

- **1 vs 2** (or 2 vs 1): same RMW/XML, same `source_shm_racing.sh` everywhere — only executables / message types change. Isolates **fixed vs variable message layout** under Fast DDS SHM racing.
- **3 vs 4** (or 4 vs 3): same `source_iceoryx.sh` and RouDi — only executables / types change. Isolates **fixed vs variable** under iceoryx.
- **1 vs 3** or **2 vs 4**: **RMW/transport differs** — use for transport comparison, not as a pure “type shape” A/B.

Keep `src/sensor_sim_cpp/include/sensor_sim_cpp/sensor_payload_profile.hpp` **unchanged** between runs in a pair so rates and intended payload sizes match. Stop all nodes (**Ctrl+C**) before switching rows. For iceoryx, one RouDi process can stay up for both runs 3 and 4.

---

### 1 — Fast DDS SHM **racing**, variable-size (`sensor_msgs`)

**Terminal 1 — publisher**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_shm_racing.sh"
ros2 run sensor_sim_cpp simulate_sensors
```

**Terminal 2 — subscriber**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_shm_racing.sh"
ros2 run sensor_sim_cpp subscribers
```

**Terminal 3 — monitor (optional)**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_shm_racing.sh"
bash "$BENCH_WS/scripts/monitor.sh" 2
```

---

### 2 — Fast DDS SHM **racing**, fixed-size (`shm_msgs`)

**Terminal 1 — publisher**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_shm_racing.sh"
ros2 run sensor_sim_cpp simulate_sensors_shm
```

**Terminal 2 — subscriber**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_shm_racing.sh"
ros2 run sensor_sim_cpp subscribers_shm
```

**Terminal 3 — monitor (optional)**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_shm_racing.sh"
bash "$BENCH_WS/scripts/monitor.sh" 2
```

---

### 3 — **iceoryx**, variable-size (`sensor_msgs`)

**RouDi** (fourth terminal; leave running for §3 and §4)

```bash
cd "$BENCH_WS"
iox-roudi -c "$BENCH_WS/config/iox_roudi_config.toml"
```

**Terminal 1 — publisher**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_iceoryx.sh"
ros2 run sensor_sim_cpp simulate_sensors
```

**Terminal 2 — subscriber**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_iceoryx.sh"
ros2 run sensor_sim_cpp subscribers
```

**Terminal 3 — monitor (optional)**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_iceoryx.sh"
bash "$BENCH_WS/scripts/monitor.sh" 2
```

---

### 4 — **iceoryx**, fixed-size (`shm_msgs`)

Reuse RouDi from §3 if it is still running.

**Terminal 1 — publisher**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_iceoryx.sh"
ros2 run sensor_sim_cpp simulate_sensors_shm
```

**Terminal 2 — subscriber**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_iceoryx.sh"
ros2 run sensor_sim_cpp subscribers_shm
```

**Terminal 3 — monitor (optional)**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_iceoryx.sh"
bash "$BENCH_WS/scripts/monitor.sh" 2
```

---

## Fixed-size messages: `shm_msgs` (`simulate_sensors_shm` / `subscribers_shm`)

Use this when you want **fixed-layout** `shm_msgs::msg::Image8m` and `PointCloud2m` on the wire (bounded arrays), and you change **how much of each buffer you fill** via `src/sensor_sim_cpp/include/sensor_sim_cpp/sensor_payload_profile.hpp` (stay within the message max sizes). This is **not** the same benchmark as `sensor_msgs` + `simulate_sensors` / `subscribers` above — do **not** mix those numbers blindly with `shm_msgs` runs: **serialization and types differ**. For a **ready-made** variable vs fixed grid under **racing SHM** and **iceoryx**, see [Compare variable-size vs fixed-size: racing Fast DDS SHM and iceoryx](#compare-variable-size-vs-fixed-size-racing-fast-dds-shm-and-iceoryx) above.

Build at least once with `shm_msgs` (see [One-time: build](#one-time-build-the-workspace)).

---

### Fast DDS + SHM (fixed `shm_msgs`)

Uses **Fast DDS shared memory** (`config/fastdds_shm.xml`). **No** RouDi.

Use the same `source_*.sh` in all three terminals. Baseline SHM:

**Terminal 1 — publisher**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_shm.sh"
ros2 run sensor_sim_cpp simulate_sensors_shm
```

**Terminal 2 — subscriber**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_shm.sh"
ros2 run sensor_sim_cpp subscribers_shm
```

**Terminal 3 — monitor**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_shm.sh"
bash "$BENCH_WS/scripts/monitor.sh" 2
```

Racing profile: use `source "$BENCH_WS/scripts/source_shm_racing.sh"` instead of `source_shm.sh` in every terminal (same `FASTRTPS_DEFAULT_PROFILES_FILE` swap as the sensor_msgs racing section).

---

### iceoryx RMW (`rmw_iceoryx_cpp`, fixed `shm_msgs`)

iceoryx is the transport; you still publish/subscribe the same **fixed-size** `shm_msgs` types. **RouDi must be running** before the three terminals.

**RouDi** (extra terminal, leave running):

```bash
cd "$BENCH_WS"
iox-roudi -c "$BENCH_WS/config/iox_roudi_config.toml"
```

**Terminal 1 — publisher**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_iceoryx.sh"
ros2 run sensor_sim_cpp simulate_sensors_shm
```

**Terminal 2 — subscriber**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_iceoryx.sh"
ros2 run sensor_sim_cpp subscribers_shm
```

**Terminal 3 — monitor**

```bash
cd "$BENCH_WS"
source "$BENCH_WS/install/setup.bash"
source "$BENCH_WS/scripts/source_iceoryx.sh"
bash "$BENCH_WS/scripts/monitor.sh" 2
```

---

**Also:** Cyclone DDS + iceoryx (`source_cyclonedds_shm.sh` / `source_cyclonedds_shm_racing.sh`) can run the same `*_shm` executables with RouDi; swap in those scripts consistently if you need that RMW on fixed types.

---

## Transport preset reference

| Script | RMW | Config |
|--------|-----|--------|
| `scripts/source_default.sh` | `rmw_fastrtps_cpp` | UDP loopback (no XML) |
| `scripts/source_shm.sh` | `rmw_fastrtps_cpp` | `config/fastdds_shm.xml` |
| `scripts/source_shm_racing.sh` | `rmw_fastrtps_cpp` | `config/fastdds_shm_racing.xml` |
| `scripts/source_cyclonedds.sh` | `rmw_cyclonedds_cpp` | `config/cyclonedds.xml` |
| `scripts/source_cyclonedds_shm.sh` | `rmw_cyclonedds_cpp` | `config/cyclonedds_shm.xml` (+ RouDi) |
| `scripts/source_cyclonedds_shm_racing.sh` | `rmw_cyclonedds_cpp` | `config/cyclonedds_shm_racing.xml` (+ RouDi) |
| `scripts/source_iceoryx.sh` | `rmw_iceoryx_cpp` | RouDi TOML (+ RouDi) |

Scripts load Jazzy from `ROS2_INSTALL` (default `$HOME/ros2_jazzy/install`); see `scripts/_ros_env.bash`.

---

## `monitor.sh`

- Run with **`bash "$BENCH_WS/scripts/monitor.sh"`** if the file is not marked executable.
- Prints transport env, CPU, SHM stats, latency/BW on `*image_raw*` / `*points*` topics; appends **`monitor_<rmw>.txt`** in the **current working directory** (usually `$BENCH_WS` if you `cd` there).
- Needs `rclpy` and optionally `sysstat` (`mpstat`) for per-core CPU.

---

## Config reference

- **`config/fastdds_shm.xml`** / **`config/fastdds_shm_racing.xml`** — Fast DDS SHM transport and QoS defaults.
- **`config/cyclonedds_shm.xml`** / **`config/cyclonedds_shm_racing.xml`** — enable Cyclone’s iceoryx path; **mempool sizing** is only in **`config/iox_roudi_config.toml`**. Racing XML adds larger DDSI receive buffer, delivery queue, and writer-history watermark vs baseline.
- **`config/iox_roudi_config.toml`** — RouDi mempools for large messages.

---

## Troubleshooting

| Symptom | Check |
|---------|--------|
| No topics in monitor | Publisher running? Same `source_*.sh` in all terminals? `ros2 topic list` |
| Permission denied on `monitor.sh` | `bash "$BENCH_WS/scripts/monitor.sh"` or `chmod +x scripts/monitor.sh` |
| SHM / RouDi errors | `kernel.shmmax`, RouDi running for Cyclone SHM / iceoryx |

---

## License

Package licenses vary by subtree; see each `package.xml` when redistributing.
