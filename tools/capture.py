import struct


def capture_crash(probe, ap):
    data = bytearray()
    first = probe.call((0x81, ap, 0))
    for offset in range(0, 80, 15):
        reply = first if offset == 0 else probe.call((0x81, ap, offset))
        count = min(15, 80 - offset)
        if len(reply) != 4 + 4 * count or reply[1:4] != bytes((0, offset, count)):
            raise OSError(f"Invalid crash chunk at word {offset}: {reply.hex()}")
        data.extend(reply[4:])
    if probe.call((0x81, ap, 0)) != first:
        raise OSError("Crash record changed during capture")
    fields = struct.unpack_from("<6Q", data, 8)
    esr, elr, spsr, boot_tick, far_valid, far = fields
    return {
        "esr": esr, "elr": elr, "spsr": spsr, "boot_tick": boot_tick,
        "far": far if far_valid else None,
        "registers": list(struct.unpack_from("<31Q", data, 0x40)),
        "sp": struct.unpack_from("<Q", data, 0x138)[0],
        "raw": data.hex(),
    }
