"""Recovery ordering with an explicitly configured, external power controller."""
from .monitor import append_event


def recover(out, failure, cycle, verify):
    result = failure["result"]
    if result not in {"exception", "stalled", "marker_missing"}:
        raise ValueError(f"Recovery requires a terminal boot outcome, got {result}")
    if result == "exception" and not failure.get("capture", {}).get("raw"):
        raise OSError("Exception capture unavailable; target power was left on")
    append_event(out, {**failure, "phase": "before_recovery"})
    cycle()
    verified = verify()
    before = failure.get("capture", {}).get("boot_tick", failure.get("snapshot", {}).get("boot_tick"))
    after = verified.get("snapshot", {}).get("boot_tick")
    fresh = before != after if before is not None and after is not None else None
    outcome = {"recovered": verified["result"] == "healthy" and fresh is True,
               "fresh_boot": fresh, "after_boot": verified}
    append_event(out, {**outcome, "phase": "after_recovery"})
    return outcome
