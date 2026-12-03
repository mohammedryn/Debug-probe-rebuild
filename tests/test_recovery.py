import tempfile
import unittest
from pathlib import Path

from tools.recovery import recover


class RecoveryTest(unittest.TestCase):
    def test_capture_is_durable_before_recovery(self):
        with tempfile.TemporaryDirectory() as d:
            journal = Path(d) / "journal"
            with journal.open("w") as out:
                def cycle():
                    self.assertIn('"raw": "0102"', journal.read_text())
                result = recover(out, {"result": "exception", "capture": {"raw": "0102"}}, cycle,
                                 lambda: {"result": "healthy"})
                self.assertTrue(result["recovered"])

    def test_refuses_to_reset_after_capture_failure(self):
        with tempfile.TemporaryFile(mode="w+") as out:
            with self.assertRaises(OSError):
                recover(out, {"result": "exception"}, self.fail, self.fail)
