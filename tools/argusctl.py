"""Local ARGUS bench commands. Start with a read-only SWD access-port scan."""
import argparse
import json
from pathlib import Path
import sys
from subprocess import SubprocessError

from .campaign import campaign
from .dap_usb import DapUsb


def scan(probe, count):
    for index in range(count):
        try:
            probe.dp(8, index << 24 | 0xf0)
            value = probe.dp(0x0f)
            print(f"AP {index:3d}: IDR 0x{value:08x}")
        except OSError as error:
            print(f"AP {index:3d}: unavailable ({error})")
            probe.dp(0, 0x1e)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--speed", type=int, default=1_000_000, help="requested SWD clock in Hz")
    parser.add_argument("--scan", type=int, default=8, help="number of AP indices to inspect")
    parser.add_argument("--ap", type=lambda value: int(value, 0), help="verified system MEM-AP for monitoring")
    parser.add_argument("--cycles", type=int, default=1)
    parser.add_argument("--timeout", type=float, default=12)
    parser.add_argument("--expect", choices=("healthy", "stalled", "exception", "marker_missing"), default="healthy")
    parser.add_argument("--log", type=Path, default=Path("build/argus-events.jsonl"))
    power = parser.add_mutually_exclusive_group()
    power.add_argument("--power-hook", type=Path, help="explicit executable that cycles only the Pi 5")
    power.add_argument("--pico-power-gate", action="store_true", help="use an explicitly enabled and wired GP6 gate")
    parser.add_argument("--recover", action="store_true")
    args = parser.parse_args()
    if not 1 <= args.scan <= 256 or not 1000 <= args.speed <= 0xffffffff:
        parser.error("scan must be 1–256 and speed must be 1000–4294967295")
    if args.ap is not None and not 0 <= args.ap <= 255:
        parser.error("AP index must be 0–255")
    if not 1 <= args.cycles <= 10000 or not 0 < args.timeout <= 600:
        parser.error("cycles must be 1–10000 and timeout must be in (0, 600]")
    if (args.cycles > 1 or args.recover) and (args.ap is None or not (args.power_hook or args.pico_power_gate)):
        parser.error("multiple boots or recovery require --ap and an explicit power backend")
    if args.power_hook:
        args.power_hook = args.power_hook.resolve()
    probe = DapUsb()
    try:
        if args.ap is None:
            print(f"DPIDR 0x{probe.connect(args.speed):08x}")
            scan(probe, args.scan)
        else:
            args.log.parent.mkdir(parents=True, exist_ok=True)
            with args.log.open("a", encoding="utf-8") as out:
                summary = campaign(probe, args, out)
                print(json.dumps(summary))
                if summary["matched"] != summary["cycles"]:
                    return 1
                if args.expect == "healthy" and args.cycles > 1 and summary["distinct_boot_identities"] != args.cycles:
                    return 1
                if summary["recovery_attempts"] != summary["recovery_successes"]:
                    return 1
        return 0
    finally:
        probe.close()


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, SubprocessError) as error:
        sys.exit(str(error))
