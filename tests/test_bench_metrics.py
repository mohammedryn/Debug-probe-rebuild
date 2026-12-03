import unittest
from tools.bench_metrics import latency_stats


class BenchMetricsTest(unittest.TestCase):
    def test_nearest_rank_is_an_observed_latency(self):
        self.assertEqual(latency_stats([2, 1]), {"count": 2, "median_us": 1.5, "p99_us": 2})
        self.assertEqual(latency_stats([]), {"count": 0})
