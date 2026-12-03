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
