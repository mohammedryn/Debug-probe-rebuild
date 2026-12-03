"""USB-only bench checks. Use --atomic with a build that advertises atomic commands."""
import argparse
from time import sleep

from .dap_usb import DapUsb


def pipeline(probe, batches):
    packets = [(0xfe, b"\0\1\4"), (0xff, b"\0\2\x40\0"),
               (0xf0, None), (4, b"\0\6" + b"2.0.0\0")]
    for _ in range(batches):
        for code, _ in packets:
            if probe.dev.write(probe.endpoint_out, bytes((0, code)), timeout=1500) != 2:
                raise OSError("Short USB write while filling the probe pipeline")
        for code, expected in packets:
            reply = bytes(probe.dev.read(probe.endpoint_in, 64, timeout=1500))
            if expected is None:
                if len(reply) != 3 or reply[:2] != b"\0\1" or not reply[2] & 1:
                    raise OSError(f"Wrong SWD capability response: {reply.hex()}")
            elif reply != expected:
                raise OSError(f"DAP_Info {code:#x}: unexpected reply {reply.hex()}")


def atomic(probe):
    import usb.core

    probe.dev.write(probe.endpoint_out, b"\x7e\x01\x09\0\0", timeout=1500)
    try:
        probe.dev.read(probe.endpoint_in, 64, timeout=35)
    except usb.core.USBTimeoutError:
        pass
    else:
        raise OSError("The queued command replied before the batch terminator")
    sleep(0.05)
    probe.dev.write(probe.endpoint_out, b"\0\xff", timeout=1500)
    for expected in (b"\x7f\x01\x09\0", b"\0\2\x40\0"):
        actual = bytes(probe.dev.read(probe.endpoint_in, 64, timeout=1500))
        if actual != expected:
            raise OSError(f"Atomic reply out of order: {actual.hex()}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--batches", type=int, default=100)
    parser.add_argument("--atomic", action="store_true")
    args = parser.parse_args()
    if args.batches < 1:
        parser.error("batches must be positive")
    probe = DapUsb()
    try:
        pipeline(probe, args.batches)
        print(f"PASS: {args.batches * 4} USB replies in the order requested")
        if args.atomic:
            atomic(probe)
            print("PASS: staggered batch waited for its terminator and replied in order")
    finally:
        probe.close()


if __name__ == "__main__":
    main()
