#!/usr/bin/env python3
"""Makes Blow Taxi's own sounds (sounds/*.wav), all synthesised here: no recordings, nobody to credit.

  python tools/gen_blow_sounds.py  -> sounds/siren.wav, radio.wav, handoff.wav, levelup.wav, bust.wav, escape.wav
                                      (44.1 kHz, mono, 16 bit)

speed_warn.wav, speed_alarm.wav, request.wav and payout.wav come from Horizon Transit's tools/gen_sounds.py.
Same input, same bytes: the noise uses a fixed seed.
"""
import math, os, random, struct

RATE = 44100
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def write(name, buf, peak_db=-3.0, fade=0.04):
    peak = max(abs(s) for s in buf) or 1.0
    gain = 10 ** (peak_db / 20) / peak
    n = int(fade * RATE)
    out = []
    for i, s in enumerate(buf):
        if i < 200:
            s *= i / 200
        if i >= len(buf) - n:
            s *= (len(buf) - i) / n
        out.append(max(-32767, min(32767, int(round(s * gain * 32767)))))
    data = struct.pack("<%dh" % len(out), *out)
    head = b"RIFF" + struct.pack("<I", 36 + len(data)) + b"WAVE"
    head += b"fmt " + struct.pack("<IHHIIHH", 16, 1, 1, RATE, RATE * 2, 2, 16)
    head += b"data" + struct.pack("<I", len(data))
    with open(os.path.join(ROOT, "sounds", name + ".wav"), "wb") as f:
        f.write(head + data)


def siren():
    """a European two-tone siren (Martinshorn), a little far away: two full cycles"""
    secs, buf, ph = 2.6, [], 0.0
    for i in range(int(secs * RATE)):
        t = i / RATE
        f = 466.0 if int(t / 0.65) % 2 == 0 else 622.0
        ph += 2 * math.pi * f / RATE
        s = math.sin(ph) + 0.45 * math.sin(2 * ph) + 0.25 * math.sin(3 * ph) + 0.12 * math.sin(5 * ph)
        swell = 0.6 + 0.4 * math.sin(math.pi * t / secs)
        buf.append(math.tanh(1.4 * s) * swell)
    return buf


def radio():
    """a police radio: a squelch burst, crackle, a short beep"""
    rnd = random.Random(7)
    buf, lp = [], 0.0
    for i in range(int(0.9 * RATE)):
        t = i / RATE
        n = rnd.uniform(-1, 1)
        lp += (n - lp) * 0.35
        band = (n - lp)
        if t < 0.12:
            s = band * 0.9 * (1 - t / 0.12) + 0.3 * band
        elif t < 0.62:
            s = 0.18 * band * (0.6 + 0.4 * math.sin(2 * math.pi * 7 * t)) + (0.5 * band if rnd.random() < 0.01 else 0)
        elif t < 0.74:
            s = 0.6 * math.sin(2 * math.pi * 1250 * t)
        else:
            s = band * 0.5 * math.exp(-(t - 0.74) * 25)
        buf.append(s)
    return buf


def chime(notes, step, decay, length):
    buf = [0.0] * int(length * RATE)
    for k, f in enumerate(notes):
        start = int(k * step * RATE)
        for i in range(len(buf) - start):
            t = i / RATE
            env = min(1.0, t / 0.005) * math.exp(-t / decay)
            buf[start + i] += env * (math.sin(2 * math.pi * f * t) + 0.3 * math.sin(4 * math.pi * f * t) + 0.12 * math.sin(6 * math.pi * f * t))
    return buf


def handoff():
    """a quiet knock-knock and a soft two-note OK"""
    buf = [0.0] * int(0.8 * RATE)
    rnd = random.Random(3)
    for at in (0.0, 0.14):
        s0 = int(at * RATE)
        for i in range(int(0.07 * RATE)):
            t = i / RATE
            buf[s0 + i] += math.exp(-t * 60) * (math.sin(2 * math.pi * 140 * t) + 0.4 * rnd.uniform(-1, 1))
    ok = chime([660.0, 990.0], 0.1, 0.18, 0.5)
    for i, s in enumerate(ok):
        buf[int(0.3 * RATE) + i] += 0.5 * s
    return buf


def levelup():
    """a rising arpeggio with a shimmer"""
    return chime([523.25, 659.25, 783.99, 1046.5, 1318.5], 0.085, 0.35, 1.3)


def bust():
    """a heavy door slam and a low falling tone"""
    rnd = random.Random(11)
    buf = []
    for i in range(int(1.2 * RATE)):
        t = i / RATE
        slam = math.exp(-t * 18) * (rnd.uniform(-1, 1) * 0.7 + math.sin(2 * math.pi * 60 * t))
        f = 220 * math.exp(-t * 1.2)
        fall = 0.5 * math.exp(-t * 2.0) * math.sin(2 * math.pi * f * t) if t > 0.15 else 0.0
        buf.append(slam + fall)
    return buf


def escape():
    """a quick upward swoosh and a bright hit"""
    rnd = random.Random(5)
    buf, lp, ph = [], 0.0, 0.0
    for i in range(int(0.9 * RATE)):
        t = i / RATE
        n = rnd.uniform(-1, 1)
        k = 0.02 + 0.5 * min(1.0, t / 0.4)
        lp += (n - lp) * k
        sw = lp * math.sin(math.pi * min(1.0, t / 0.45)) * (1.0 if t < 0.45 else 0.0)
        ph += 2 * math.pi * 880 / RATE
        hit = 0.6 * math.exp(-(t - 0.42) * 6) * (math.sin(ph) + 0.5 * math.sin(1.5 * ph)) if t >= 0.42 else 0.0
        buf.append(sw + hit)
    return buf


def main():
    os.makedirs(os.path.join(ROOT, "sounds"), exist_ok=True)
    write("siren", siren(), -4.0, 0.15)
    write("radio", radio(), -6.0)
    write("handoff", handoff(), -5.0)
    write("levelup", levelup(), -4.0, 0.2)
    write("bust", bust(), -3.0, 0.2)
    write("escape", escape(), -4.0, 0.2)
    print("sounds written")


if __name__ == "__main__":
    main()
