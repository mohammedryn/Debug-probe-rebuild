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
    outcome = {"recovered": verified["result"] == "healthy", "after_boot": verified}
    append_event(out, {**outcome, "phase": "after_recovery"})
    return outcome
