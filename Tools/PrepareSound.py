"""Render the Sound recordings into the game's 32 kHz stereo PCM assets.
Run with a folder of the named WAV recordings. Existing game clips are usable
without this optional tool. Requires Python 3.10+, numpy, scipy and soundfile.
"""
import argparse
from pathlib import Path
from functools import lru_cache
from fractions import Fraction
import wave
import numpy as np
import soundfile as sf
from scipy import signal

RATE = 32000
parser = argparse.ArgumentParser()
parser.add_argument('originals', type=Path)
parser.add_argument('--out', type=Path, default=Path(__file__).resolve().parents[1]/'Content'/'Soundscape')
args = parser.parse_args()
args.out.mkdir(parents=True, exist_ok=True)

@lru_cache(maxsize=5)
def raw(name):
    x, hz = sf.read(args.originals / (name+'.wav'), dtype='float32', always_2d=True)
    if x.shape[1] != 2 or hz != 48000:
        raise ValueError(f'{name} should be 48 kHz stereo')
    return x

def segment(name, start, end, speed=1., hp=35., lp=14900.):
    x = raw(name)[round(start*48000):round(end*48000)]
    assert len(x) >= (end-start)*48000-2
    r = Fraction(RATE / (48000*speed)).limit_denominator(256)
    x = signal.resample_poly(x, r.numerator, r.denominator, axis=0)
    sos = signal.butter(2, [hp, lp], fs=RATE, btype='bandpass', output='sos')
    return signal.sosfilt(sos, x, axis=0).astype(np.float32)

def gain(db):
    return 10**(db/20)

def taper(x, fade_in=.003, fade_out=.035):
    a = min(round(fade_in*RATE), len(x)//2)
    b = min(round(fade_out*RATE), len(x)//2)
    x[:a] *= np.linspace(0.,1.,a)[:,None]
    x[-b:] *= np.linspace(1.,0.,b)[:,None]
    return x

def write(name, x):
    assert x.ndim==2 and x.shape[1]==2 and np.isfinite(x).all()
    peak = np.max(np.abs(x))
    level = np.sqrt(np.mean(x*x))
    assert peak < .965 and level > .00025, (name,peak,level)
    with wave.open(str(args.out / (name+'.wav')), 'wb') as out:
        out.setparams((2,2,RATE,0,'NONE',''))
        out.writeframes(np.rint(x*32767).astype('<i2').tobytes())
    print(f'{name:14} {len(x)/RATE:7.3f}s   peak {20*np.log10(peak):6.2f}  rms {20*np.log10(level):6.2f}')

# Preserve each opening downbeat. The recorded tail beyond the loop point
# overlaps the start, so a voice never needs to schedule or seek at a seam.
def loop(name, start, period, overlap, db, hp, lp):
    x = segment(name, start, start+period+overlap, hp=hp, lp=lp)
    n, b = round(period*RATE), round(overlap*RATE)
    assert len(x)>=n+b
    t = np.linspace(0.,1.,b,dtype='float32')[:,None]
    if name in ['Brook','Stream']:
        x[:b] = x[:b]*np.sin(t*np.pi/2)+x[n:n+b]*np.cos(t*np.pi/2)
    else:
        x[:b] *= np.minimum(1., t*overlap/.006)
        x[:b] += x[n:n+b]*(.5+.5*np.cos(t*np.pi))
    x=x[:n]
    # A compact defence may defeat the giant quickly. Start four beats
    # before the melodic answer and preserve the complete loop.
    if name == 'Colossus':
        x = np.roll(x, -15*RATE, axis=0)
    # Gently tame isolated large splashes, leave much quieter birds in place.
    if name in ['Brook','Stream']:
        threshold = 6.*np.sqrt(np.mean(x*x))
        x = np.tanh(x/threshold)*threshold
    x *= min(gain(db)/np.sqrt(np.mean(x*x)),.90/np.max(np.abs(x)))
    assert np.max(np.abs(x[0]-x[-1]))<.035
    write(name,x)

loop('Pines',0.,72.62,1.45,-22,44,14700)
loop('March',0.,80.,.54,-22,42,14400)
loop('Colossus',0.,50.,.65,-22,36,14300)
loop('Brook',.30,43.7,1.8,-29,136,11100)
loop('Stream',.28,27.85,1.7,-29,195,6800)
raw.cache_clear()

# One-shots are built from isolated foley and acoustic gestures. Delays,
# material layers and filtering are baked so combat does no resampling work
# except a small per-voice pitch change during playback.
def take(name, start, end, speed=1., hp=45, lp=14400, fade=.04):
    x = taper(segment(name,start,end,speed,hp,lp),.002,fade)
    return x/max(1.e-7,np.max(np.abs(x)))

def cut(bank):
    return lambda *args, **kw: take(bank,*args,**kw)

f,a,g,p,c,s = map(cut,['Foley','Arsenal','Guard','Pines','Colossus','Signals'])
def layer(*parts):
    layers=[(round(t*RATE),x*gain(db)) for t,x,db in parts]
    out=np.zeros((max(i+len(x) for i,x in layers),2),np.float32)
    for i,x in layers:
        out[i:i+len(x)] += x
    return out

def emit(name, peak, *versions):
    for i,x in enumerate(versions):
        x=x.copy()
        x *= gain(peak)/np.max(np.abs(x))
        write(name+str(i+1),x)

wood1=f(31.14,31.44)
wood2=f(31.79,32.06)
wood3=f(32.08,32.36)
click=f(.11,.32)
coin=a(18.58,19.59)
jewel=f(15.90,17.19)
ring=g(10.85,11.6)
grit=g(17.64,18.19)
rocks=f(28.80,29.64)
hit=f(22.04,22.44,.81)
emit('Touch',-13, f(31.17,31.33,1.5,320,6300), f(31.83,31.99,1.36,300,6900), f(32.10,32.27,1.54,350,6600))
emit('PickTower',-12,layer((0,wood3,0),(.035,f(15.91,16.24,1.26),-12)),
     layer((0,wood1,0),(.039,f(15.91,16.19,1.49),-12)))
emit('Orders',-13,layer((0,wood2,0),(.056,click,-4)),layer((0,wood1,0),(.056,f(5.9,6.2),-6)))
emit('Refuse',-10,layer((0,hit,-1),(.102,f(22.87,23.4,.60,80,1400),0)))
emit('Place',-8,layer((0,hit,0),(.082,grit,-7),(.155,f(22.86,23.34),-2),(.086,g(.73,1.25,.78),-4)),
     layer((0,g(15.69,16.39,1.2),-6),(.01,f(22.86,23.26,.8),0),(.16,hit,-4)))
emit('Collect',-9,layer((0,coin,0),(.06,f(25.95,26.88,1.15),-6)))
emit('Chime',-9,layer((0,wood2,-3),(.013,jewel,0),(.09,p(.39,1.70,1.2,130,7400,.16),-6)))
emit('Specialize',-8,layer((0,hit,-2),(.018,p(.0,1.8,1.78,155,11500,.27),0),(.156,jewel,-3),(.33,f(15.91,16.59,1.34),-5)))
emit('Bell',-9,layer((0,p(.01,2.33,1.17,90,10300,.55),0),(.083,jewel,-4)))
emit('Drum',-7,layer((0,c(.587,1.68,1,44,8100,.19),0),(.14,g(7.09,7.63,.83),-8)))
emit('Success',-7,s(.14,7.18,fade=.44))
emit('Lost',-7,s(9.17,16.8,fade=.8))
emit('Damage',-6,layer((0,g(10.83,11.66,.59),-2),(.008,c(.578,1.53,.79,43,5000,.17),0),(.18,g(13.49,14.12,.68),-5)))

# The crossbow is primarily wood and a short tension snap. Impacts on
# armour ring differently from hits against unarmoured troops.
for_bow = [
    layer((0,f(st,st+.27,rate,160,9700),0),(.008,a(lo,lo+.36,rate,110,10900),-5),
          (.018,f(14.47,15.17,2.85,600,9700),-9),(.016,wood,-7))
    for st,lo,rate,wood in [(.113,.425,1.,wood1),(1.973,2.76,.86,wood2),(3.969,5.14,.94,wood3)]]
emit('Fire',-12,*for_bow)
emit('BoltHit',-15,g(.19,.55,1.21),g(1.3,1.71,1.22),f(22.04,22.28,1.29,110,5000))
emit('ArmorHit',-16,g(10.856,11.41,1.11),g(12.11,12.62,1.06),g(13.52,14.22,.99))
emit('Cannon',-8,layer((0,a(7.13,8.65,1.10,48),0),(.025,f(8.005,9.47,1.54),-5)),
     layer((0,a(10.61,12.27,1.05,46),0),(.013,hit,-3),(.035,f(8.,9.81,1.69),-7)),
     layer((0,f(8.013,9.67,1.48,71),0),(.018,a(7.14,8.54,.91,82,6000),-2),(.07,wood1,-7)))
emit('ShellHit',-9,layer((0,f(8.,9.76,1.13,42),0),(.048,grit,-3),(.061,rocks,-7)),
     layer((0,a(10.6,12.46,.83,48,6200),0),(.037,rocks,-5),(.074,g(19.18,20.11),-8)),
     layer((0,f(27.988,28.96,1.16,58),0),(.038,g(19.22,20.08,1.18,75),-4),(.066,a(7.14,8.71,.97),-5)))
emit('RayHit',-13,layer((0,f(14.24,15.71,2.12,280,10300),0),(.003,f(15.908,16.55,1.35),-5)),
     layer((0,f(14.37,15.72,1.92,250,9450),0),(.004,f(15.907,16.63,1.185),-6)),
     layer((0,f(14.50,15.52,2.68,320,8860),0),(.007,f(15.906,16.56,1.04),-5)))
emit('FrostHit',-15,layer((0,f(20.,20.58,1.4,290,10800),-3),(.035,f(15.908,16.74,.89,310,7800),0)),
     layer((0,f(20.015,20.53,1.37),-2),(.03,f(15.91,16.59,.76,235,7890),-1)))
emit('Shatter',-10,layer((0,f(18.07,19.01,1.45),0),(.01,jewel,-3),(.03,g(19.01,19.42,1.32),-6)),
     layer((0,f(18.087,18.92,1.69),0),(.028,g(18.94,19.32,1.4),-4),(.08,jewel,-3)))
emit('Burst',-6,layer((0,a(14.55,16.91,1.16,44),0),(.218,a(7.14,9.32,.82),-2),(.267,rocks,-7)))
emit('Step',-23,*(g(t,t+.40,1.04,115,4000) for t in (.165,.749,1.296,1.823,2.347)))
emit('BodyFall',-13,layer((0,g(.161,.59,.84),0),(.014,grit,-4)),layer((0,g(1.279,1.7,.81),0),(.027,rocks,-5)))
emit('MailFall',-12,g(5.805,6.9,1.12),g(7.06,8.25,1.23))
emit('Stomp',-7,layer((0,f(27.99,29.61,.82,35),0),(.013,hit,-3),(.104,g(19.15,19.92,.82),-5)))
emit('GiantStep',-15,layer((0,g(2.36,2.86,.56),0),(.03,rocks,-5)),layer((0,g(.715,1.27,.57),0),(.018,grit,-7)))
emit('StoneFall',-6,layer((0,f(27.99,29.88,.78,34),0),(.035,a(10.6,12.15,.7,43),-4),(.063,g(19.14,21.93,1.23),-5)))
