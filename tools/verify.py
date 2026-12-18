"""Null the C++ core against captured plugin output. usage: verify.py <capture.npz> <ratioIdx>
Run from the original project dir (needs signals.py)."""
import sys, subprocess, numpy as np
from signals import build, run_list
cap = np.load(sys.argv[1]); ridx = sys.argv[2]
sig = {k: build(k)[0].astype(np.float32) for k in ('long', 'short')}
tot = []
for i, (kind, a, r) in enumerate(run_list()):
    sig[kind].tofile('/tmp/in.f32')
    subprocess.run(['/tmp/verify', ridx, str(a), str(r), '/tmp/in.f32', '/tmp/out.f32'], check=True)
    y = np.fromfile('/tmp/out.f32', dtype=np.float32).astype(np.float64)
    ref = cap[f'run{i}'].astype(np.float64)
    null = 10*np.log10(np.mean((y-ref)**2)/np.mean(ref**2))
    tot.append(null)
    print(f"A{a:.0f} R{r:.0f} {kind:5}: null {null:6.1f} dB")
print("mean null %.1f dB, worst %.1f dB" % (np.mean(tot), np.max(tot)))
