import struct
import unittest
from tools.monitor import decode_snapshot


class SnapshotTest(unittest.TestCase):
    def test_decodes_the_retained_heartbeat(self):
        data = struct.pack("<BBIIIQQQ", 0x84, 0, 10, 2, 62500000, 4, 62500016, 16)
        self.assertEqual(decode_snapshot(data)["heartbeat"], 4)
        self.assertEqual(decode_snapshot(data)["boot_tick"], 16)
        self.assertEqual(decode_snapshot(b"\x84\x03"), {"mailbox_status": 3})
        with self.assertRaises(OSError):
            decode_snapshot(b"\x84\x00")
