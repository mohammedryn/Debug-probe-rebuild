import json
import os
import struct

RESULTS = ("pending", "healthy", "stalled", "exception", "unavailable", "incomplete", "marker_missing")


def decode_triage(reply):
    if len(reply) != 12 or reply[0] != 0x82 or reply[1] >= len(RESULTS):
        raise OSError(f"Invalid triage reply: {reply.hex()}")
    result, mailbox, crash, elapsed = struct.unpack("<BBBQ", reply[1:])
    return {"result": RESULTS[result], "mailbox": mailbox, "crash": crash, "elapsed_us": elapsed}


def append_event(out, event):
    out.write(json.dumps(event) + "\n")
    out.flush()
    os.fsync(out.fileno())


def watch(probe, ap, timeout, out, context, expected="healthy"):
    from time import monotonic, sleep
    from .capture import capture_crash

    probe.expect((0x83, ap))
    deadline = monotonic() + timeout
    events = set()
    event = {"result": "unavailable"}
    while monotonic() < deadline:
        event = decode_triage(probe.call((0x82,)))
        result = event["result"]
        if result == "exception":
            try:
                event["capture"] = capture_crash(probe, ap)
            except OSError as error:
                event["capture_error"] = str(error)
        if result not in events:
            append_event(out, {**context, **event})
            events.add(result)
        if result in {"exception", "stalled", "marker_missing"} or result == expected == "healthy":
            return event
        sleep(0.15)
    return {**event, "deadline_expired": True}
