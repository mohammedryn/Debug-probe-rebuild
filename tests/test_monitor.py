import struct
import tempfile
import unittest
from pathlib import Path

from tools.monitor import append_event, decode_triage


class MonitorTest(unittest.TestCase):
    def test_decodes_probe_status(self):
        event = decode_triage(struct.pack("<BBBBQ", 0x82, 3, 0, 0, 123))
        self.assertEqual(event, {"result": "exception", "mailbox": 0, "crash": 0, "elapsed_us": 123})
        with self.assertRaises(OSError):
            decode_triage(b"\x82\xff")

    def test_writes_a_reopenable_event(self):
        with tempfile.TemporaryDirectory() as d:
            path = Path(d) / "events.jsonl"
            with path.open("w") as out:
                append_event(out, {"result": "exception"})
                self.assertEqual(path.read_text(), '{"result": "exception"}\n')
