#!/usr/bin/env python3
"""One rclpy init: latency + bandwidth for multiple topics. Stdin: lines \"topic type\" (from ros2 topic list -t)."""
from __future__ import annotations

import re
import sys
import time
from collections import defaultdict

import rclpy
from rclpy.node import Node
from rclpy.qos import DurabilityPolicy, QoSProfile, ReliabilityPolicy
from rosidl_runtime_py.utilities import get_message

DURATION = 2.0
QOS = QoSProfile(
    depth=10,
    reliability=ReliabilityPolicy.BEST_EFFORT,
    durability=DurabilityPolicy.VOLATILE,
)


def _normalize_type(typ: str) -> str:
    """`ros2 topic list -t` prints types as [pkg/msg/Foo]; get_message needs pkg/msg/Foo."""
    typ = typ.strip()
    if len(typ) >= 2 and typ[0] == "[" and typ[-1] == "]":
        typ = typ[1:-1].strip()
    return typ


def parse_lines() -> list[tuple[str, str]]:
    out: list[tuple[str, str]] = []
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        parts = line.split(None, 1)
        if len(parts) < 2:
            continue
        topic, typ = parts[0], _normalize_type(parts[1])
        if not re.search(r"image_raw|points", topic):
            continue
        out.append((topic, typ))
    return out


class MultiProbe(Node):
    def __init__(self, topic_types: list[tuple[str, str]]) -> None:
        super().__init__("bench_monitor_probe")
        self._lat: dict[str, list[float]] = defaultdict(list)
        self._bc: dict[str, int] = defaultdict(int)
        self._bb: dict[str, int] = defaultdict(int)
        uniq: dict[str, str] = {}
        for topic, tstr in topic_types:
            uniq.setdefault(topic, tstr)
        self._order = list(uniq.keys())

        for topic, tstr in uniq.items():
            cls = get_message(tstr)

            def cb(msg, t: str = topic) -> None:
                recv_ns = time.time_ns()
                if hasattr(msg, "header") and msg.header.stamp:
                    st = msg.header.stamp
                    stamp_ns = int(st.sec) * 1_000_000_000 + int(st.nanosec)
                    if stamp_ns > 0:
                        self._lat[t].append((recv_ns - stamp_ns) / 1000.0)
                if hasattr(msg, "data"):
                    self._bb[t] += len(msg.data)
                    self._bc[t] += 1

            self.create_subscription(cls, topic, cb, QOS)


def main() -> None:
    topic_types = parse_lines()
    if not topic_types:
        return

    rclpy.init()
    node = MultiProbe(topic_types)
    deadline = time.time() + DURATION
    while time.time() < deadline:
        rclpy.spin_once(node, timeout_sec=0.05)

    order = list(node._order)
    lat_snap = {k: list(v) for k, v in node._lat.items()}
    bc_snap = dict(node._bc)
    bb_snap = dict(node._bb)

    node.destroy_node()
    rclpy.shutdown()

    for topic in order:
        samples = lat_snap.get(topic, [])
        if samples:
            avg = sum(samples) / len(samples)
            print(f"lat\t{topic}\t{avg:.0f}\t{min(samples):.0f}\t{max(samples):.0f}\t{len(samples)}")
        else:
            print(f"lat\t{topic}\tno_data")

    for topic in order:
        c = bc_snap.get(topic, 0)
        b = bb_snap.get(topic, 0)
        if c > 0 and DURATION > 0:
            mibs = (b / DURATION) / (1024.0 * 1024.0)
            hz = c / DURATION
            print(f"bw\t{topic}\t{mibs:.2f}\t{hz:.1f}")
        else:
            print(f"bw\t{topic}\tno_data")


if __name__ == "__main__":
    main()
