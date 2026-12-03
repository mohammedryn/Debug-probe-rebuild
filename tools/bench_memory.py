"""Use the same standard CMSIS-DAP transfers on stock and ARGUS."""
import struct


class MemoryWindow:
    def __init__(self, probe, ap):
        self.probe = probe
        select = ap << 24
        probe.dp(8, select | 0xf0)
        identity = probe.dp(0x0f)
        if identity & 0x0fffe000 != 0x04770000 or identity & 15 not in (1, 4, 5, 7, 8):
            raise OSError(f"AP {ap} IDR {identity:#010x} does not identify an Arm system MEM-AP")
        config = probe.dp(7)
        probe.dp(8, select)
        csw = probe.dp(3)
        if not csw & 0x40:
            raise OSError("MEM-AP DeviceEn is clear")
        if config & 2:
            probe.dp(9, 0)
        probe.dp(1, (csw & ~0x37) | 0x12)

    def read(self, address, words):
        if not 1 <= words <= 15 or address & 3 or (address & 1023) + words * 4 > 1024:
            raise ValueError("The word block must be aligned and contained within one 1 KiB window")
        self.probe.dp(5, address)
        reply = self.probe.call(struct.pack("<BBHB", 6, 0, words, 15))
        if len(reply) != 4 + words * 4 or struct.unpack_from("<BHB", reply) != (6, words, 1):
            raise OSError(f"Invalid MEM-AP block response: {reply.hex()}")
        return reply[4:]
