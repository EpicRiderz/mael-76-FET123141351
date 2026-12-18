"""Test signals shared by the capture and fitting scripts."""
import numpy as np

SR = 96000


def _seg(f, level_db, secs, phase_t0):
    n = int(round(secs * SR))
    return f, level_db, n


def build(kind):
    """Returns (x, amp, freq_per_sample, step_indices). kind: 'long' or 'short'."""
    segs = []  # (freq, level_db, seconds)
    if kind == 'long':
        segs.append((1000.0, -60.0, 0.3))
        for L in np.arange(-44.0, -1.0, 3.0):
            segs.append((1000.0, float(L), 0.3))
        segs.append((1000.0, -60.0, 2.6))
    # burst section (5 kHz carrier)
    segs += [
        (5000.0, -50.0, 0.3),
        (5000.0, -20.0, 0.3),
        (5000.0, -50.0, 1.0),
        (5000.0, -8.0, 0.02),
        (5000.0, -50.0, 1.0),
        (5000.0, -8.0, 0.002),
        (5000.0, -50.0, 0.5),
    ]
    if kind == 'long':
        segs += [(100.0, -14.0, 0.5), (100.0, -56.0, 0.6)]
    amp, freq, steps = [], [], []
    pos = 0
    for f, L, secs in segs:
        n = int(round(secs * SR))
        amp.append(np.full(n, 10 ** (L / 20.0)))
        freq.append(np.full(n, f))
        steps.append(pos)
        pos += n
    amp = np.concatenate(amp)
    freq = np.concatenate(freq)
    phase = 2 * np.pi * np.cumsum(freq) / SR
    x = amp * np.sin(phase)
    return x, amp, freq, np.array(steps)


RATIOS = ['4:1', '8:1', '12:1', '20:1', 'ALL']
KNOBS = [1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0]


def run_list():
    """(kind, attack, release) for each capture run of one ratio."""
    runs = [('long', 4.0, r) for r in KNOBS]
    runs += [('short', a, 7.0) for a in KNOBS if a != 4.0]
    return runs
