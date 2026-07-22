#!/usr/bin/env python3
"""Generate soft UI sounds for Bank CrownLedger (44.1kHz 16-bit mono WAV)."""
import math, struct, wave

SR = 44100

def write(name, samples):
    with wave.open(f"assets/sfx/{name}.wav", "w") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes(b"".join(struct.pack("<h", max(-32767, min(32767, int(s * 32767)))) for s in samples))
    print(f"assets/sfx/{name}.wav  {len(samples)/SR*1000:.0f}ms")

def tone(freq, dur, vol=0.5, decay=18.0, harm=0.0):
    n = int(SR * dur)
    out = []
    for i in range(n):
        t = i / SR
        env = math.exp(-decay * t) * min(1.0, i / 80)   # fast attack, exp decay
        s = math.sin(2 * math.pi * freq * t)
        if harm: s += harm * math.sin(4 * math.pi * freq * t)
        out.append(vol * env * s)
    return out

def mix(a, b, offset):
    n = max(len(a), offset + len(b))
    out = [0.0] * n
    for i, s in enumerate(a): out[i] += s
    for i, s in enumerate(b): out[offset + i] += s
    return out

# click: tiny soft tick — short, quiet, high, fast decay
write("click", tone(2100, 0.05, vol=0.22, decay=90))

# type: even subtler blip for keypresses
write("type", tone(1600, 0.04, vol=0.14, decay=110))

# success: gentle two-note chime (E6 -> B6), soft harmonics
write("success", mix(tone(1318.5, 0.28, vol=0.30, decay=12, harm=0.15),
                     tone(1975.5, 0.34, vol=0.26, decay=10, harm=0.15), int(SR * 0.09)))

# error: muted low thud (sine at 150Hz with quick decay + tiny knock)
write("error", mix(tone(150, 0.22, vol=0.55, decay=22),
                   tone(90, 0.18, vol=0.30, decay=25), int(SR * 0.02)))
