import struct
import unittest

from tools.capture import capture_crash


class Probe:
    def call(self, packet):
        offset = packet[2]
        values = self.words[offset:offset + 15]
        return struct.pack(f"<BBBB{len(values)}I", 0x81, 0, offset, len(values), *values)


class CaptureTest(unittest.TestCase):
    def test_preserves_and_decodes_all_registers(self):
        probe = Probe()
        probe.words = list(range(80))
        probe.words[0:2] = [2, 0x200]
        probe.words[10:16] = [0, 0, 0, 0, 0x58454752, 1]
        result = capture_crash(probe, 1)
        self.assertEqual(result["elr"], (5 << 32) | 4)
        self.assertIsNone(result["far"])
        self.assertEqual(len(result["registers"]), 31)
        self.assertEqual(len(bytes.fromhex(result["raw"])), 320)
