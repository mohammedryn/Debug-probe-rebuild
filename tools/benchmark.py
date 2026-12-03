"""Repeat one matched probe workload and retain raw per-operation timings."""
import argparse
import hashlib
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
    parser.add_argument("--ap", type=lambda value: int(value, 0), help="verified system MEM-AP index")
    parser.add_argument("--image", type=Path, help="raw target image whose first 60 bytes are at --address")
    parser.add_argument("--address", type=lambda value: int(value, 0), default=0x80000)
    parser.add_argument("--speed", type=int, default=1_000_000)
    args = parser.parse_args()
    if args.count < 1:
        parser.error("count must be positive")
    if (args.ap is None) != (args.image is None):
        parser.error("the memory workload requires both --ap and --image")
    if args.ap is not None and not 0 <= args.ap <= 255:
        parser.error("AP index must be 0–255")
    identity = (0x2e8a, 0x000c) if args.stock else (0xcafe, 0x4010)
    probe = DapUsb(*identity)
    try:
        result = {"revision": args.revision, "vid_pid": identity, "conditions": args.conditions}
        if args.ap is None:
            expected = probe.call((0, 0xfe))
            if len(expected) != 3 or expected[:2] != b"\0\1" or not expected[2]:
                raise OSError(f"Invalid packet credit response: {expected.hex()}")
            timings = run(probe, lambda: probe.call((0, 0xfe)), expected, args.count)
            result["workload"] = "usb_info"
        else:
            image = args.image.read_bytes()
            expected = image[:60]
            if len(expected) != 60:
                raise ValueError("Image must contain at least 60 bytes")
            dpidr = probe.connect(args.speed)
            window = MemoryWindow(probe, args.ap)
            timings = run(probe, lambda: window.read(args.address, 15), expected, args.count)
            result.update(workload="swd_memory_60_bytes", image_sha256=hashlib.sha256(image).hexdigest(),
                          address=args.address, ap=args.ap, dpidr=dpidr, requested_swclk_hz=args.speed,
                          payload_bytes_per_second=round(60 * args.count * 1e6 / sum(timings)))
        result.update(latency_us=timings, **latency_stats(timings))
        with args.out.open("x") as out:
            json.dump(result, out, indent=2)
        print(json.dumps({k: v for k, v in result.items() if k != "latency_us"}))
    finally:
        probe.close()


if __name__ == "__main__":
    main()
