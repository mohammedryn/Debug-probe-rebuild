"""Run repeated boot observations while preserving each raw result."""
from statistics import median
import struct
from subprocess import run
from time import monotonic, sleep

from .monitor import append_event, watch
from .recovery import recover


def boot_link(probe, speed, limit=10):
    until = monotonic() + limit
    while True:
        try:
            return probe.connect(speed)
        except OSError:
            if monotonic() >= until:
                raise
            sleep(0.25)


def observe(probe, args, out, context, expected):
    try:
        identity = boot_link(probe, args.speed)
    except OSError as error:
        return {"result": "unavailable", "error": str(error)}
    return watch(probe, args.ap, args.timeout, out, {**context, "dpidr": identity}, expected)


def campaign(probe, args, out):
    results = []
    def cycle():
        if args.pico_power_gate:
            probe.expect(b"\x85" + struct.pack("<H", 2000), timeout=4000)
        else:
            run([args.power_hook], check=True, timeout=45)
    for index in range(args.cycles):
        context = {"cycle": index + 1, "expected": args.expect}
        if args.cycles > 1:
            cycle()
        result = observe(probe, args, out, context, args.expect)
        results.append(result)
        append_event(out, {**context, **result, "phase": "result"})
        if args.recover and result["result"] in {"exception", "stalled", "marker_missing"}:
            recover(out, {**context, **result}, cycle, lambda: observe(probe, args, out, context, "healthy"))
    timings = [r["elapsed_us"] for r in results if "elapsed_us" in r and not r.get("deadline_expired")]
    matched = sum(r["result"] == args.expect for r in results)
    return {"cycles": len(results), "matched": matched,
            "median_classification_us": median(timings) if timings else None}
