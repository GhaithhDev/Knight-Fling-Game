"""Small synthesis kit behind build_audio.py: every sound in the game is made from these pieces.

Signals are mono numpy arrays at RATE samples per second, roughly -1 to 1.
"""
import wave

import numpy as np

RATE = 44100
_rng = np.random.default_rng(7)  # fixed, so rebuilding gives the same files


def seconds(length):
    return np.arange(int(length * RATE)) / RATE


def note(name):
    """'D4' to hertz; '#' and 'b' work."""
    steps = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}[name[0]]
    steps += name.count("#") - name.count("b")
    return 440.0 * 2 ** ((steps + 12 * (int(name[-1]) + 1) - 69) / 12)


def decay(length, half_life, attack=0.002):
    """Fades to half every half_life seconds after a short attack."""
    t = seconds(length)
    return np.minimum(t / attack, 1.0) * 0.5 ** (t / half_life)


def tone(freq, length, harmonics=(1.0,)):
    """A pitch (number, or an array gliding over time) with the given strengths of its harmonics."""
    t = seconds(length)
    phase = 2 * np.pi * np.cumsum(np.broadcast_to(freq, t.shape)) / RATE
    return sum(a * np.sin(phase * (k + 1)) for k, a in enumerate(harmonics))


def glide(start, end, length, curve=1.0):
    return start * (end / start) ** (np.linspace(0, 1, int(length * RATE)) ** curve)


def noise(length):
    return _rng.uniform(-1, 1, int(length * RATE))


def band(signal, low, high):
    """Keeps only the frequencies between low and high, with soft edges."""
    spectrum = np.fft.rfft(signal)
    f = np.fft.rfftfreq(len(signal), 1 / RATE)
    gain = 1 / (1 + (low / np.maximum(f, 1e-3)) ** 4) / (1 + (f / high) ** 4)
    return np.fft.irfft(spectrum * gain, len(signal))


def pluck(freq, length, brightness=0.5, damping=0.996):
    """A plucked gut string (Karplus-Strong)."""
    period = int(RATE / freq)
    ring = band(noise(period / RATE + 0.001)[:period], 60, 900 + 7000 * brightness)
    count = int(length * RATE)
    out = np.empty(count)
    out[:period] = ring[:count]
    keep = damping ** 1.0
    for start in range(period, count, period):  # one period at a time: each is the last one, smoothed
        last = out[start - period:start]
        smooth = keep * (0.5 * last + 0.25 * np.roll(last, 1) + 0.25 * np.roll(last, -1))
        out[start:start + period] = smooth[:count - start]
    fade = min(count, int(0.02 * RATE))
    out[-fade:] *= np.linspace(1, 0, fade)
    return out / (np.abs(out).max() + 1e-9)


def bell(freq, length, half_life, partials=((1, 1.0), (2.76, 0.5), (5.4, 0.25), (8.9, 0.12))):
    """Struck metal: partials that are not whole multiples; the high ones die first."""
    return sum(a * tone(freq * r, length) * decay(length, half_life / r ** 0.6) for r, a in partials)


def mix(*parts):
    """Sums (start time, gain, signal) parts into one signal."""
    size = max(int(at * RATE) + len(s) for at, _, s in parts)
    out = np.zeros(size)
    for at, gain, s in parts:
        begin = int(at * RATE)
        out[begin:begin + len(s)] += gain * s
    return out


def loop_mix(length, parts):
    """Like mix, but whatever rings past the end wraps to the start, so the loop has no seam."""
    size = int(round(length * RATE))
    out = np.zeros(size)
    for at, gain, s in parts:
        index = (int(at * RATE) + np.arange(len(s))) % size
        np.add.at(out, index, gain * s)
    return out


def room(signal, amount=0.25, length=0.5, wrap=False):
    """A stone room: a decaying cloud of echoes."""
    tail = band(noise(length), 200, 4500) * decay(length, length / 6, 0.004)
    tail /= np.sqrt((tail ** 2).sum())
    size = len(signal) if wrap else len(signal) + len(tail)
    wet = np.fft.irfft(np.fft.rfft(signal, size) * np.fft.rfft(tail, size), size)
    dry = np.zeros(size)
    dry[:len(signal)] = signal
    return dry + amount * wet


def drive(signal, amount):
    return np.tanh(signal * amount) / np.tanh(amount)


def save(path, signal, peak=0.89, fade=True):
    signal = signal - signal.mean()
    if fade:
        edge = int(0.004 * RATE)
        signal[-edge:] *= np.linspace(1, 0, edge)
    signal = signal * peak / np.abs(signal).max()
    with wave.open(path, "wb") as f:
        f.setnchannels(1)
        f.setsampwidth(2)
        f.setframerate(RATE)
        f.writeframes((signal * 32767).astype("<i2").tobytes())
