"""Render the two new weapons' short mechanical effects. Requires numpy, scipy.
The seed and filter parameters below produce the 32 kHz stereo WAVs in Soundscape.
"""
from pathlib import Path
import argparse
import wave
import numpy as np
from scipy import signal

HZ = 32000
ROOT = Path(__file__).resolve().parents[1] / "Content" / "Soundscape"


def render(kind, take):
    rng = np.random.default_rng(713 * take + sum(kind.encode()))
    duration = {"ArcStrike": .56, "BladeCast": .405, "BladeTurn": .36}[kind]
    t = np.arange(round(duration * HZ)) / HZ
    rate = .965 if take == 1 else 1.045

    def noise(lo, hi):
        band = signal.butter(2, [lo, hi], fs=HZ, btype="bandpass", output="sos")
        samples = signal.sosfilt(band, rng.normal(size=len(t)))
        return samples / samples.std()

    def impulse(when, decay, attack=.0005):
        u = np.maximum(0., t-when)
        return (1.-np.exp(-u/attack))*np.exp(-u/decay)

    def sweep(hz, glide):
        return np.sin(2*np.pi*rate*(hz*t + .5*glide*t*t))

    if kind == "ArcStrike":
        # A short air crack, staggered dielectric snaps and a receding rumble.
        air = noise(870, 9600)
        snap = np.zeros_like(t)
        for n in range(14):
            delay = .002 + rng.uniform(.002, .017)*n
            snap += impulse(delay, rng.uniform(.002, .008)) * np.exp(-12*delay)
        charge = np.tanh(2.8*(air + sweep(900, -2290))) * snap
        body = noise(75, 390)*impulse(.009, .095, .005)
        sound = 1.23*charge + .45*air*impulse(0, .025) + .32*body
        sound += .13*noise(390, 3400)*impulse(.023, .092)*(.65 + .35*sweep(78, -110))
        peak = -11.
    else:
        returning = kind == "BladeTurn"
        # Passing vanes modulate the rush of air and two inharmonic steel modes.
        u = (t-(.109 if returning else .072)) / (.065 if returning else .051)
        wind = np.exp(-.5*u*u)
        teeth = .62+.38*sweep(27 if returning else 18, -43 if returning else 52)
        sound = (.21*noise(310, 1250) + .095*noise(2100, 7000))*wind*teeth
        contact = .09 if returning else .012
        sound += .36*noise(1700, 8200)*impulse(contact, .012)
        glide = -2950 if returning else 2670
        sound += .11*(sweep(1680, glide)+.42*sweep(3094, 1.53*glide))*impulse(contact, .075)
        if not returning:
            sound += .31*noise(95, 330)*impulse(.001, .041)
        peak = -16.5 if returning else -12.5
    # Short, quiet early reflections provide width without overriding game panning.
    stereo = np.column_stack((sound.copy(), sound.copy()))
    for ear, delay in enumerate([.019, .027]):
        start = round(delay*HZ)
        stereo[start:, ear] += .16*sound[:-start]
    stereo *= np.minimum(1., (duration-t)*45)[:, None]
    stereo *= (10**(peak/20))/np.abs(stereo).max()
    return np.rint(stereo*32767).astype("<i2")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", type=Path, default=ROOT)
    out = parser.parse_args().out
    out.mkdir(parents=True, exist_ok=True)
    for name in ("ArcStrike", "BladeCast", "BladeTurn"):
        for take in (1, 2):
            data = render(name, take)
            stem = name+str(take)
            with wave.open(str(out / (stem+".wav")), "wb") as dest:
                dest.setparams((2, 2, HZ, 0, "NONE", ""))
                dest.writeframes(data.tobytes())
            db = 10*np.log10(np.mean((data.astype(float)/32768)**2))
            print(f"{stem} {len(data)/HZ:.3f} s {db:.1f} dB RMS")


if __name__ == "__main__":
    main()
