"""Repeat one matched probe workload and retain raw per-operation timings."""
import argparse
import json
from pathlib import Path
from time import perf_counter_ns

from .bench_memory import MemoryWindow
from .bench_metrics import latency_stats
from .dap_usb import DapUsb


def run(probe, operation, expected, count):
    result = []
    for _ in range(count):
        start = perf_counter_ns()
        reply = operation()
        result.append((perf_counter_ns() - start) / 1e3)
        if reply != expected:
            raise OSError(f"Returned data differs from the expected {len(expected)} bytes")
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stock", action="store_true")
    parser.add_argument("--revision", required=True)
    parser.add_argument("--count", type=int, default=500)
    parser.add_argument("--out", required=True, type=Path)
    parser.add_argument("--conditions", required=True, help="host transport, wiring, and measured SWCLK if applicable")
    args = parser.parse_args()
    if args.count < 1:
        parser.error("count must be positive")
    identity = (0x2e8a, 0x000c) if args.stock else (0xcafe, 0x4010)
    probe = DapUsb(*identity)
    try:
        expected = probe.call((0, 0xfe))
        timings = run(probe, lambda: probe.call((0, 0xfe)), expected, args.count)
        result = {"revision": args.revision, "vid_pid": identity, "workload": "usb_info",
                  "conditions": args.conditions, "latency_us": timings, **latency_stats(timings)}
        with args.out.open("x") as out:
            json.dump(result, out, indent=2)
        print(json.dumps({k: v for k, v in result.items() if k != "latency_us"}))
    finally:
        probe.close()


if __name__ == "__main__":
    main()
