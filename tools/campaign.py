"""Run repeated boot observations while preserving each raw result."""
from collections import Counter
import struct
from subprocess import run
from time import monotonic, sleep

from .bench_metrics import latency_stats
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
        return watch(probe, args.ap, args.timeout, out, {**context, "dpidr": identity}, expected)
    except OSError as error:
        return {"result": "unavailable", "error": str(error)}


def campaign(probe, args, out):
    results = []
    recovery = []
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
            outcome = recover(out, {**context, **result}, cycle,
                              lambda: observe(probe, args, out, context, "healthy"))
            recovery.append(outcome["recovered"])
    timings = [r["elapsed_us"] for r in results if "elapsed_us" in r and not r.get("deadline_expired")]
    outcomes = Counter(r["result"] for r in results)
    summary = {"cycles": len(results), "expected": args.expect, "matched": outcomes[args.expect],
               "outcomes": dict(outcomes), "classification_latency": latency_stats(timings),
               "recovery_attempts": len(recovery), "recovery_successes": sum(recovery)}
    if args.expect == "healthy" and args.cycles > 1 and outcomes["healthy"] == len(results):
        summary["zero_failures_independent_95pct_upper_bound"] = 1 - 0.05 ** (1 / len(results))
    return summary
