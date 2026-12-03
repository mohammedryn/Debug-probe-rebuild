import unittest
from tools.campaign import summarize


class CampaignTest(unittest.TestCase):
    def test_noop_power_hook_cannot_create_independent_boots(self):
        same = {"result": "healthy", "snapshot": {"boot_tick": 10}}
        summary = summarize([same, same], "healthy", [])
        self.assertEqual(summary["distinct_boot_identities"], 1)
        self.assertNotIn("zero_failures_independent_95pct_upper_bound", summary)

    def test_distinct_healthy_boots_receive_conditional_bound(self):
        boots = [{"result": "healthy", "snapshot": {"boot_tick": tick}} for tick in (11, 12)]
        summary = summarize(boots, "healthy", [])
        self.assertEqual(summary["distinct_boot_identities"], 2)
        self.assertAlmostEqual(summary["zero_failures_independent_95pct_upper_bound"], 1 - 0.05 ** 0.5)
