#!/usr/bin/env python3
"""Check a Deepena IQ probe CSV. DSP block times are nominal. Snapshot times are measured."""
import argparse
import cmath
import csv
import math
import statistics


def check(rows):
    if len(rows) not in (128,152,256) or len({r['dial_hz'] for r in rows}) != 1:
        raise ValueError('Expected 128, 152 or 256 samples at one dial frequency')
    times = [r['t_us'] for r in rows]
    gaps = [b-a for a, b in zip(times, times[1:])]
    if times[0] or min(gaps) <= 0 or max(gaps) > 50000:
        raise ValueError('Invalid timestamps')
    signal = []
    for r in rows:
        amp, phase = r['amplitude_u16'], r['phase_u16']
        if not (0 <= amp <= 65535 and 0 <= phase <= 65535):
            raise ValueError('Invalid detector word')
        z = cmath.rect(amp, math.tau * phase / 65536)
        if max(abs(r['i_est']-z.real), abs(r['q_est']-z.imag)) > 0.55:
            raise ValueError('Inconsistent I/Q conversion')
        signal.append(z)
    power = sum(abs(z)**2 for z in signal)
    if not power or len({r['phase_u16'] for r in rows}) < 2:
        raise ValueError('No phase variation or zero amplitude')
    rate = (len(rows)-1)*1e6 / times[-1]
    if len(rows) in (128,152):
        print("DSP block: timestamps and pair rate are nominal, not bus throughput")
        rate = min((40625,42188),key=lambda v:abs(v-rate))
        if any(t!=round(i*1e6/rate) for i,t in enumerate(times)):
            raise ValueError("Invalid DSP time grid")
        times = [i*1e6/rate for i in range(len(rows))]
    # Nonuniform Fourier sum, limited to half the mean pair rate each side.
    # A peak can be an alias. DC here is detector DC, not the dial frequency.
    def score(f):
        fit = sum(z * cmath.exp(-1j*math.tau*f*t*1e-6) for t,z in zip(times, signal))
        return abs(fit)**2/(len(rows)*power)
    best = max((score(k*rate/512), k*rate/512) for k in range(-256,256))
    print(f"{rows[0]['dial_hz']} Hz | {rate:.1f} pairs/s | gaps min/median/max "
          f"{min(gaps)}/{statistics.median(gaps):g}/{max(gaps)} us")
    print(f"Strongest apparent detector tone {best[1]:+.1f} Hz | coherent fraction {best[0]:.1%}")
    return best


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('csv_file')
    args = parser.parse_args()
    with open(args.csv_file, newline='', encoding='utf-8-sig') as source:
        check([{k:int(v) for k,v in row.items()} for row in csv.DictReader(source)])
