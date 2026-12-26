"""Summarize elapsed seconds and native motor units from lens.swift."""
import csv
import json
import math
import sys


def summarize(rows, threshold=10):
    if threshold < 1:
        raise ValueError('Motor threshold must be positive')
    samples = [(float(t), int(p)) for t, p in rows]
    if len(samples) < 2 or any(not math.isfinite(t) or t < 0 for t,p in samples):
        raise ValueError('Invalid or insufficient timestamps')
    anchor = samples[0][1]
    direction = travel = 0
    times, turns = [], []
    for (prev, _), (t, p) in zip(samples, samples[1:]):
        if t < prev:
            raise ValueError('Non-monotonic timestamps')
        delta = p - anchor
        if abs(delta) < threshold:
            continue
        if direction * delta < 0:
            turns.append(round(t*1000, 1))
        direction = 1 if delta > 0 else -1
        anchor = p
        travel += abs(delta)
        times.append(t)
    return dict(samples=len(samples), threshold=threshold, start=samples[0][1],
                end=samples[-1][1], travel=travel, reversals_ms=turns,
                first_motion_ms=round(times[0]*1000, 1) if times else None,
                last_motion_ms=round(times[-1]*1000, 1) if times else None,
                duration_ms=round(samples[-1][0]*1000, 1))


if __name__ == '__main__':
    print(json.dumps(summarize(csv.reader(sys.stdin)), indent=2))
