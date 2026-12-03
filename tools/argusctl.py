"""Local ARGUS bench commands. Start with a read-only SWD access-port scan."""
import argparse
import sys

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
    args = parser.parse_args()
    if not 1 <= args.scan <= 256 or not 1000 <= args.speed <= 0xffffffff:
        parser.error("scan must be 1–256 and speed must be 1000–4294967295")
    probe = DapUsb()
    try:
        print(f"DPIDR 0x{probe.connect(args.speed):08x}")
        scan(probe, args.scan)
    finally:
        probe.close()


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError) as error:
        sys.exit(str(error))
