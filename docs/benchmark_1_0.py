#!/usr/bin/env python3
"""BunueloPS logs: reproducible summary, NOT automatic release certification."""
import argparse
import re
import statistics as stats
from pathlib import Path

def num(pattern, data):
    m = re.search(pattern, data)
    return float(m.group(1)) if m else None

def read_run(path, mode, start, end, rtpt_range, level):
    text = Path(path).read_text(encoding="utf-8", errors="replace")
    game = re.search(r"^game=(.*?) clock=(\S+) frameskip=(\d+) mode=(\S+) CPU=\S+ GPU=(\S+) sync=(\S+)", text, re.M)
    if not game:
        raise ValueError(f"{path}: no game header")
    game_name, clock, skip, mode_found, gpu, sync = game.groups()
    if mode_found != mode or clock != "35" or gpu != "PICA" or sync != "1":
        raise ValueError(f"{path}: expected clock 35, PICA, sync 1, mode {mode}; found {game.groups()}")
    bios = re.search(r"loaded BIOS=(\S+) CPU=(\S+)", text)
    audio = re.search(r"AV fps=(\S+) audio=(\S+) mode=(\S+)", text)
    if not bios or bios.group(2) != "JIT" or not audio or audio.group(2) != "1":
        raise ValueError(f"{path}: missing JIT/BIOS/audio confirmation")
    rows = []
    for b in re.split(r"(?=^ms=)", text, flags=re.M)[1:]:
        t = num(r"^ms=(\d+)", b)
        if t is None or t < start or t > end:
            continue
        if not re.search(r"^ms=.* CPU=JIT ", b):
            raise ValueError(f"{path}: CPU not JIT at {t} ms")
        l = num(r"auto_level=(\d+)", b)
        if level is not None and l != level:
            continue
        n = num(r"gte_profile .*?frames=(\d+)", b)
        rtpt = num(r"gte_group rtpt calls=(\d+)", b)
        if rtpt_range and (not n or rtpt is None or not rtpt_range[0] <= rtpt/n <= rtpt_range[1]):
            continue
        metrics = [num(r" fps=([\d.]+)", b), num(r" video_fps=([\d.]+)", b),
                   num(r"unsampled=([\d.]+)", b),
                   num(r"gte_profile raw_est_ms=([\d.]+)", b),
                   num(r"gte_group light .*?raw_est_ms=([\d.]+)", b),
                   num(r"gpu_cmd=([\d.]+)", b), num(r" irq=([\d.]+)", b),
                   num(r"audio_stats received=\d+ dropped=(\d+)", b),
                   num(r"audio_stats .*?underruns=(\d+)", b)]
        if any(v is None for v in metrics) or metrics[2] <= 0:
            raise ValueError(f"{path}: incomplete metrics at {t} ms")
        rows.append(metrics)
    if not rows:
        raise ValueError(f"{path}: no matching intervals")
    means = list(map(stats.mean, zip(*rows)))
    # Audio counters are cumulative; report range, not summed across intervals.
    means[7] = max(r[7] for r in rows) - min(r[7] for r in rows)
    means[8] = max(r[8] for r in rows) - min(r[8] for r in rows)
    return (game_name, clock, skip, mode_found, gpu, sync, bios.group(1), audio.group(1), audio.group(3)), len(rows), means

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--baseline", nargs="+", required=True)
    p.add_argument("--candidate", nargs="+", required=True)
    p.add_argument("--mode", choices=["FS0", "FS1", "FS2", "AUTO"], default="FS1")
    p.add_argument("--start-ms", type=int, default=30000)
    p.add_argument("--end-ms", type=int, default=90000)
    p.add_argument("--level", type=int)
    p.add_argument("--rtpt-range", nargs=2, type=float)
    a = p.parse_args()
    config = None
    groups = []
    if a.start_ms >= a.end_ms:
        p.error("start must be before end")
    for name, paths in (("baseline", a.baseline), ("candidate", a.candidate)):
        values = []
        print(name)
        for path in paths:
            cfg, count, v = read_run(path, a.mode, a.start_ms, a.end_ms, a.rtpt_range, a.level)
            if config is None:
                config = cfg
            if config != cfg:
                raise ValueError(f"incomparable configuration: {path}")
            values.append(v)
            print(f"  {Path(path).name}: {count} intervals, emu={v[0]:.3f}, video={v[1]:.3f}, core={v[2]:.3f} ms, audio delta drops/underruns={v[7]:.0f}/{v[8]:.0f}")
        groups.append([stats.median(x) for x in zip(*values)])
    base, new = groups
    print("\nMetric                  baseline     candidate")
    for label, b, n in zip(("EMU FPS", "Visual FPS", "Core unsampled ms", "GTE raw ms", "Light raw ms", "GPU cmd ms", "IRQ ms", "Audio drop delta", "Audio underrun delta"), base, new):
        print(f"{label:24} {b:9.3f} {n:12.3f}")
    print(f"Core throughput change: {(base[2]/new[2]-1)*100:+.2f}%")
    if base[1] > 0:
        print(f"Visual FPS change: {(new[1]/base[1]-1)*100:+.2f}%")
    print(f"5% core throughput target: <= {base[2]/1.05:.3f} ms")
    if a.mode == "AUTO" or a.rtpt_range or len(a.baseline) < 3 or len(a.candidate) < 3:
        print("EXPLORATORY ONLY: use fixed FS1 and >=3 paired runs for release.")
    print("Manual validation required: same scene/input/time window, audio, save, image, compatibility and run-to-run variability.")

if __name__ == "__main__":
    main()
