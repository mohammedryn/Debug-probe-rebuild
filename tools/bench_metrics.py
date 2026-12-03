from math import ceil
from statistics import median


def latency_stats(samples):
    ordered = sorted(samples)
    if not ordered:
        return {"count": 0}
    return {"count": len(ordered), "median_us": median(ordered),
            "p99_us": ordered[ceil(0.99 * len(ordered)) - 1]}
