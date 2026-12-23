"""Makes every sound and the music from scratch and writes them to SourceArt/export/audio as WAV files.

    blender -b --factory-startup -P SourceArt/audio/build_audio.py [-- Name ...]

S_ files are one-off sounds, L_ files loop. SourceArt/unreal/import_audio.py brings them into /Game/Audio.
The tune is original. Blender is only used because its Python comes with numpy.
"""
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from synth import (RATE, band, bell, decay, drive, glide, loop_mix, mix, noise, note, pluck, room, save,  # noqa: E402
                   seconds, tone)

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "export", "audio")


# -- building blocks ---------------------------------------------------------------------------------

def thump(start, end, length, half_life):
    return tone(glide(start, end, length, 0.5), length) * decay(length, half_life)


def crack(length, low, high, half_life):
    return band(noise(length), low, high) * decay(length, half_life, 0.0008)


def knock(freq, length=0.12):
    """Wood on wood."""
    return bell(freq, length, 0.018, ((1, 1.0), (1.7, 0.6), (2.9, 0.35))) + 0.5 * crack(length, 800, 5000, 0.004)


def whoosh(length, low, high, peak=0.4):
    """Air rushing past: noise whose pitch rises to the peak and falls."""
    t = np.linspace(0, 1, int(length * RATE))
    shape = np.where(t < peak, t / peak, (1 - t) / (1 - peak)) ** 1.6
    n = noise(length)
    dull, sharp = band(n, low, (low * high) ** 0.5), band(n, (low * high) ** 0.5, high)
    return shape * (dull * (1 - shape * 0.5) + sharp * shape)


def brass(freq, length, swell=0.03):
    t = seconds(length)
    vibrato = freq * (1 + 0.004 * np.sin(2 * np.pi * 5.5 * t) * np.minimum(t / 0.25, 1))
    body = tone(vibrato, length, (1, 0.75, 0.6, 0.42, 0.28, 0.18, 0.1))
    shape = np.minimum(t / swell, 1) * np.minimum((length - t) / 0.06, 1) * (0.75 + 0.25 * np.exp(-t * 6))
    return body * shape * 0.35


def melody(names, step, voice, gain=1.0):
    return [(k * step, gain, voice(note(n))) for k, n in enumerate(names) if n]


# -- one-off sounds ------------------------------------------------------------------------------------

def ratchet():
    return mix((0, 1, knock(620, 0.07)), (0.012, 0.6, crack(0.04, 2500, 9000, 0.004)))


def release():
    return mix((0, 1, knock(310, 0.14)), (0.01, 0.8, whoosh(0.22, 250, 2400, 0.7)), (0, 0.7, thump(150, 70, 0.15, 0.03)))


def launch_soft():
    return mix((0, 0.9, thump(130, 55, 0.35, 0.06)), (0, 0.5, knock(240)), (0, 0.7, whoosh(0.5, 200, 2200, 0.2)))


def launch():
    twang = pluck(92, 0.6, 0.7, 0.985)
    return drive(mix((0, 1.2, thump(170, 45, 0.5, 0.08)), (0, 0.8, knock(260)), (0, 0.55, twang), (0.01, 1.0, whoosh(0.7, 220, 3800, 0.18))), 1.6)


def launch_perfect():
    ring = mix(*[(k * 0.055, 0.32, bell(note(n), 0.9, 0.14)) for k, n in enumerate(("D5", "A5", "D6", "F#6"))])
    return mix((0, 1, launch()), (0.05, 0.75, ring))


def guard_hit():
    helm = bell(410, 0.55, 0.07, ((1, 1.0), (1.51, 0.8), (2.42, 0.6), (3.9, 0.5), (5.3, 0.3)))
    boing = tone(glide(240, 520, 0.22, 0.6), 0.22, (1, 0.3)) * decay(0.22, 0.05)
    return drive(mix((0, 0.8, helm), (0, 1.0, thump(210, 80, 0.2, 0.035)), (0, 0.6, crack(0.05, 1500, 8000, 0.006)), (0.03, 0.35, boing)), 1.4)


def crate_break():
    bits = [(0.015 + 0.03 * k * (1 + 0.3 * np.sin(k * 5)), 0.7 * 0.8 ** k, knock(380 + 170 * ((k * 3) % 5), 0.09)) for k in range(8)]
    return drive(mix((0, 1, crack(0.3, 300, 5200, 0.035)), (0, 0.9, thump(190, 70, 0.2, 0.03)), *bits), 1.5)


def hay_bounce():
    spring = tone(glide(130, 430, 0.32, 0.7), 0.32, (1, 0.35, 0.12)) * decay(0.32, 0.09)
    return mix((0, 0.9, crack(0.28, 900, 6500, 0.05)), (0, 0.8, thump(140, 80, 0.2, 0.05)), (0.02, 0.55, spring))


def spikes():
    scrape = mix(*[(k * 0.022, 0.6 * 0.85 ** k, bell(1500 + 230 * ((k * 2) % 5), 0.25, 0.03)) for k in range(6)])
    return mix((0, 0.8, scrape), (0, 1.0, thump(120, 50, 0.25, 0.05)), (0, 0.6, crack(0.12, 2000, 9000, 0.02)))


def mud():
    t = seconds(0.32)
    bubble = tone(glide(190, 95, 0.32) * (1 + 0.35 * np.sin(2 * np.pi * 23 * t)), 0.32, (1, 0.4)) * decay(0.32, 0.06)
    return mix((0, 0.9, bubble), (0, 0.9, crack(0.3, 180, 1500, 0.05)), (0.05, 0.4, crack(0.16, 500, 2600, 0.03)))


def coin():
    return mix((0, 0.6, bell(note("B5"), 0.12, 0.05, ((1, 1), (2, 0.35), (3.01, 0.2)))),
               (0.05, 1.0, bell(note("E6"), 0.42, 0.08, ((1, 1), (2, 0.35), (3.01, 0.2)))))


def shield():
    return room(mix(*melody(("D5", "F#5", "A5", "D6"), 0.06, lambda f: 0.6 * bell(f, 0.7, 0.12, ((1, 1), (2, 0.5), (3, 0.25), (4.2, 0.12))))), 0.3)


def thud():
    return mix((0, 1, thump(120, 48, 0.28, 0.045)), (0, 0.55, crack(0.18, 120, 1300, 0.03)))


def dash():
    steel = bell(2300, 0.5, 0.09, ((1, 1), (1.34, 0.7), (1.93, 0.5)))
    return mix((0, 1.0, whoosh(0.42, 500, 7500, 0.25)), (0.02, 0.16, steel))


def slam():
    t = 0.34
    fall = tone(glide(900, 260, t), t, (1, 0.2)) * np.linspace(0.2, 1, int(t * RATE)) ** 1.5
    return mix((0, 0.25, fall), (0, 0.9, whoosh(t, 300, 3600, 0.85)))


def slam_impact():
    return drive(mix((0, 1.4, thump(150, 34, 0.7, 0.11)), (0, 0.8, crack(0.4, 150, 2600, 0.06)), (0, 0.35, bell(330, 0.6, 0.09))), 2.0)


def smash():
    return drive(mix((0, 1.1, thump(220, 50, 0.4, 0.06)), (0, 0.9, crack(0.25, 700, 7500, 0.03)), (0.0, 0.4, bell(880, 0.5, 0.07)), (0.03, 0.4, bell(1320, 0.5, 0.07))), 1.8)


def combo_up():
    return mix(*melody(("A4", "D5", "A5"), 0.05, lambda f: 0.7 * pluck(f, 0.6, 0.9, 0.99) + 0.25 * bell(f * 2, 0.6, 0.06)))


def fanfare():
    parts = []
    for start, length, names in ((0, 0.13, ("D4", "A4")), (0.15, 0.13, ("D4", "A4")), (0.3, 0.13, ("F#4", "A4")), (0.45, 0.65, ("D4", "A4", "D5"))):
        parts += [(start, 0.6, brass(note(n), length)) for n in names]
    return room(mix(*parts), 0.4, 0.8)


def victory():
    parts = []
    line = ((0, 0.2, ("D4", "A4")), (0.22, 0.2, ("D4", "A4")), (0.44, 0.2, ("D4", "A4")), (0.66, 0.5, ("Bb3", "F4", "Bb4")),
            (1.2, 0.5, ("C4", "G4", "C5")), (1.74, 1.5, ("D4", "A4", "D5", "F#5")))
    for start, length, names in line:
        parts += [(start, 0.5, brass(note(n), length)) for n in names]
        parts.append((start, 0.9, thump(110, 55, 0.4, 0.08)))
    parts += [(1.74 + 0.08 * k, 0.22, bell(note(n), 1.2, 0.2)) for k, n in enumerate(("D6", "F#6", "A6", "D7"))]
    return room(mix(*parts), 0.45, 1.1)


def upgrade():
    hammer = mix((0, 1, bell(1250, 0.5, 0.07)), (0, 0.6, crack(0.05, 2000, 9000, 0.005)), (0, 0.5, thump(180, 90, 0.1, 0.02)))
    return mix((0, 0.6, hammer), (0.13, 0.75, hammer), (0.24, 0.55, shield()))


def deny():
    return mix((0, 1, knock(190, 0.12)), (0.09, 0.9, knock(160, 0.14)))


def press():
    return mix((0, 1, knock(430, 0.1)), (0, 0.5, thump(200, 110, 0.08, 0.02)))


def tick():
    return knock(980, 0.05)


def tally_done():
    return mix(*melody(("A4", "D5"), 0.08, lambda f: 0.7 * pluck(f, 0.7, 0.8, 0.992) + 0.2 * bell(f * 2, 0.7, 0.08)))


# -- loops ---------------------------------------------------------------------------------------------

BEAT = 0.2           # an eighth note; six to a bar, a brisk jig
BARS = 24
MUSIC_SECONDS = BARS * 6 * BEAT

# One string per bar, six eighths; '-' holds. In D dorian. A A' B B' form with a turn at the end.
_A1 = ["D5 - A4 F4 G4 A4", "D5 - E5 F5 E5 D5", "C5 - G4 E4 G4 C5", "A4 - - A4 G4 F4"]
_A2 = ["D5 - A4 F4 G4 A4", "D5 - E5 F5 G5 A5", "G5 F5 E5 C5 D5 E5", "D5 - - D5 - -"]
_B1 = ["F5 - G5 A5 - F5", "E5 - F5 G5 - E5", "D5 - E5 F5 E5 D5", "C5 B4 A4 G4 - A4"]
_B2 = ["Bb4 - D5 F5 - D5", "C5 - E5 G5 - E5", "A5 G5 F5 E5 D5 C5", "D5 - - D5 - -"]
_C1 = ["A4 - - D5 - -", "C5 - - G4 - -", "F4 - G4 A4 - F4", "E4 - - A4 - -"]
_C2 = ["A4 - - D5 - E5", "F5 - E5 C5 - A4", "Bb4 - A4 G4 A4 C5", "D5 - - - - -"]
TUNE = _A1 + _A2 + _B1 + _B2 + _C1 + _C2
CHORDS = "Dm Dm C Am  Dm Dm C Dm  F C Dm C  Bb C Am Dm  Dm C F Am  Dm F Gm Dm".split()
VOICINGS = {"Dm": ("D3", "A3", "D4", "F4"), "C": ("C3", "G3", "C4", "E4"), "Am": ("A2", "E3", "A3", "C4"), "F": ("F2", "C3", "A3", "C4"),
            "Bb": ("Bb2", "F3", "Bb3", "D4"), "Gm": ("G2", "D3", "Bb3", "D4")}


def tune():
    parts = []
    for bar, line in enumerate(TUNE):
        for k, name in enumerate(line.split()):
            if name != "-":
                accent = 1.0 if k in (0, 3) else 0.78
                parts.append(((bar * 6 + k) * BEAT, 0.62 * accent, pluck(note(name), 1.3, 0.75, 0.993)))
    for bar, chord in enumerate(CHORDS):  # the thumb: bass on one, then a broken chord
        low, *rest = VOICINGS[chord]
        parts.append((bar * 6 * BEAT, 0.6, pluck(note(low), 2.0, 0.35, 0.996)))
        for k, name in zip((2, 3, 5), rest):
            parts.append(((bar * 6 + k) * BEAT, 0.27, pluck(note(name), 1.2, 0.4, 0.994)))
    return room(loop_mix(MUSIC_SECONDS, parts), 0.3, 0.9, wrap=True)


def drums():
    deep = mix((0, 1, thump(120, 62, 0.45, 0.08)), (0, 0.25, crack(0.08, 200, 1800, 0.012)))
    high = mix((0, 0.7, thump(260, 170, 0.18, 0.03)), (0, 0.5, crack(0.1, 500, 4000, 0.014)))
    jingle = band(noise(0.16), 5500, 13000) * decay(0.16, 0.022)
    parts = []
    for bar in range(BARS):
        for k, gain in ((0, 1.0), (3, 0.72)) + (((5, 0.5),) if bar % 2 else ()):
            parts.append(((bar * 6 + k) * BEAT, 0.95 * gain, deep))
        for k, gain in ((2, 0.55), (4, 0.4), (5, 0.6)) if bar % 4 != 3 else ((1, 0.5), (2, 0.6), (4, 0.6), (5, 0.75)):
            parts.append(((bar * 6 + k) * BEAT, gain * 0.7, high))
        for k in range(6):
            parts.append(((bar * 6 + k) * BEAT, 0.3 if k in (0, 3) else 0.14, jingle))
    for bar, chord in enumerate(CHORDS):  # a low bowed drone under the drums
        length = 6 * BEAT + 0.12
        t = seconds(length)
        shape = np.minimum(t / 0.06, 1) * np.minimum((length - t) / 0.12, 1) * (0.8 + 0.2 * np.cos(2 * np.pi * t / (3 * BEAT)))
        for name, gain in zip(VOICINGS[chord][:3], (0.11, 0.07, 0.045)):
            parts.append((bar * 6 * BEAT, gain, tone(note(name) * (1 + 0.002 * np.sin(2 * np.pi * 5 * t)), length, (1, 0.7, 0.5, 0.4, 0.25, 0.15)) * shape))
    return room(loop_mix(MUSIC_SECONDS, parts), 0.22, 0.6, wrap=True)


def wind():
    """Noise shaped in frequency only is seamless by nature: the transform treats it as a loop."""
    length = 6.0
    base = band(noise(length), 160, 700) + 0.35 * band(noise(length), 700, 2200)
    t = seconds(length)
    gusts = 1 + 0.22 * np.sin(2 * np.pi * 3 * t / length) + 0.14 * np.sin(2 * np.pi * 7 * t / length + 1)
    return base * gusts


SOUNDS = {
    "S_Ratchet": ratchet, "S_Release": release, "S_LaunchSoft": launch_soft, "S_Launch": launch, "S_LaunchPerfect": launch_perfect,
    "S_GuardHit": guard_hit, "S_CrateBreak": crate_break, "S_HayBounce": hay_bounce, "S_Spikes": spikes, "S_Mud": mud,
    "S_Coin": coin, "S_Shield": shield, "S_Thud": thud, "S_Dash": dash, "S_Slam": slam, "S_SlamImpact": slam_impact, "S_Smash": smash,
    "S_ComboUp": combo_up, "S_Fanfare": fanfare, "S_Victory": victory, "S_Upgrade": upgrade, "S_Deny": deny, "S_Press": press,
    "S_Tick": tick, "S_TallyDone": tally_done, "L_Tune": tune, "L_Drums": drums, "L_Wind": wind,
}


def main():
    os.makedirs(OUT, exist_ok=True)
    wanted = (sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []) or list(SOUNDS)
    for name in wanted:
        signal = SOUNDS[name]()
        save(os.path.join(OUT, f"{name}.wav"), signal, fade=name.startswith("S_"))
        print(f"{name}: {len(signal) / RATE:.2f} s")


main()
