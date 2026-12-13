"""Render 'A Feather on the Ford', an original 6/8 miniature and location cues.
Run offline with Python, numpy, scipy and ffmpeg. No samples or network inputs.
"""
from pathlib import Path
import subprocess
import numpy as np
from scipy import signal

ROOT = Path(__file__).resolve().parents[2] / "art/music"
RATE = 32000
TAU = np.pi * 2
rng = np.random.default_rng(701)
beat = 1/4  # one eighth note, dotted quarter = 80
duration = 64 * 6 * beat
track = np.zeros((round(RATE * duration), 2))
def time(seconds):
    return np.arange(round(RATE * seconds)) / RATE

def filtered(t, lo, hi):
    sos = signal.butter(2, (lo, hi), 'bandpass', fs=RATE, output='sos')
    y = signal.sosfilt(sos, rng.standard_normal(len(t)))
    return y / np.std(y)

def place(wave, start, vol, pan):
    first = round(start * RATE) % len(track)
    stereo = wave[:, None] * vol * np.sqrt([1-pan, 1+pan])
    n = min(len(wave), len(track)-first)
    track[first:first+n] += stereo[:n]
    if n < len(wave):
        track[:len(wave)-n] += stereo[n:]

def note(part, start, key, length, amp, pan):
    sustain = length * beat
    release = {'harp': 2.0, 'flute': .22, 'bow': .54, 'felt': 2.4, 'bell': 3.6}[part]
    t = time(sustain + release)
    hz = 440 * 2 ** ((key-69 + rng.normal(0,.014)) / 12)
    p = TAU * hz * t
    if part == 'flute':
        v = np.sin(TAU*(4.94+rng.uniform(-.27,.3))*t)
        phase = p - 1.2*(1-np.exp(-23*t)) + hz*.0012 * v * np.minimum(t*2.8, 1)
        wave = np.sin(phase)+.14*np.sin(phase*2)+.052*np.sin(phase*3)+.019*filtered(t,1200,4500)
        wave *= (1-np.exp(-t*19))*(.91+v*.032+.07*np.sin(t*4))
    elif part == 'bow':
        wave = np.zeros_like(t)
        for detune in [-.054,.007,.071]:
            phase = p*2**(detune/12)+rng.uniform(0,TAU)+.105*np.sin(t*TAU*rng.uniform(3.4,5.6))
            for h, level in enumerate([.39,.17,.145,.081,.07,.041,.018],1):
                wave += level*np.sin(phase*h)
        wave *= (1-np.exp(-t*3.6))*(.82+.18*np.sin(3*t))
    else:
        harmonics = {'harp':[1,.42,.15,.16,.07,.045], 'felt':[1,.33,.18,.065,.042], 'bell':[1,.24,.09,.045]}[part]
        wave = np.zeros_like(t)
        for i, level in enumerate(harmonics,1):
            ratio = [1,2.006,3.98,5.34][i-1] if part=='bell' else i*(1+i*i*.00013)
            wave += level*np.sin(p*ratio)*np.exp(-t*i*(1.92 if part=='harp' else .78))
        if part=='felt':
            wave += .25*np.sin(p*1.0019)*np.exp(-t*1.2)+.023*filtered(t,190,1800)*np.exp(-t*40)
        wave *= 1-np.exp(-t*(95 if part=='felt' else 290))
    wave *= np.cos(np.maximum(0,t-sustain)/release*np.pi*.5)**2
    place(wave, start*beat+rng.normal(0,.009), amp*rng.uniform(.91,1.04), pan)

# Eight-bar phrases. Each motif tuple is (onset, MIDI pitch, length in eighths).
harmony = [
    (38,50,57,61,66,69),(37,52,57,61,64,71),(35,50,54,57,62,66),(33,49,52,57,64,69),
    (31,47,54,57,62,69),(30,45,50,57,62,66),(28,47,52,55,62,66),(33,45,52,59,62,64),
    (35,50,54,57,61,66),(30,45,52,57,61,69),(31,50,55,59,62,66),(38,45,50,57,61,66),
    (28,47,52,55,59,66),(33,49,52,57,59,64),(38,50,54,57,64,69),(33,52,57,59,62,69)]
a = [(0,69,3.7),(4,66,1),(5,64,.9),(6,66,3),(9,69,1.8),(11,73,.9),
     (12,74,4.5),(17,73,.8),(18,69,3.7),(23,66,.85),(24,67,2.7),(27,71,2.8),
     (30,69,2.6),(33,66,1.8),(35,62,.95),(36,64,5.5),(43,62,1.8),(45,64,1.7)]
b = [(0,66,2.7),(3,69,1.8),(5,71,.88),(6,73,3.9),(10,69,1.8),(12,71,3.7),
     (16,74,1),(17,76,.93),(18,78,3.8),(23,74,.9),(24,76,2.9),(27,71,2.8),
     (30,69,2),(32,71,.83),(33,73,2.7),(36,74,6.6)]
c = [(0,78,2.8),(3,76,.95),(4,74,1.65),(6,73,2.7),(9,69,2.8),(12,71,2.4),(15,66,2.7),
     (18,64,4.4),(24,62,2.6),(27,66,2.5),(30,69,3),(33,74,1.75),(35,73,.79),(36,71,5.6),(42,69,4.2)]
for bar in range(64):
    chord = harmony[bar%16]
    start = bar*6
    swell = [ .65,.84,.84,1,.93,1,.78,.56 ][bar//8]
    note('felt',start,chord[0]+12,4,.19*swell,-.1)
    if 7 < bar < 56:
        for index in (0,1,3,4):
            note('bow',start-.42,chord[index],6.32,.124*swell,[-.05,-.4,.45,.2,.54][index])
    order = [(1,2,3,5,4,2),(1,3,4,5,3,4),(1,2,4,3,4,5),(1,2,3,4,5,3)][bar%4]
    for i, k in enumerate(order):
        if (bar>=56 or bar<4) and i in [2,4,5]: continue
        note('harp',start+i,chord[k]+(12 if k<=2 else 0),1.7,.117*swell*(1.22 if i%3==0 else .84),-.42+k*.065)
    if bar%4 in [1,3] and bar<60:
        note('bell',start+3,chord[5]+12,1,.039,.43)
    if bar%8==7 and bar<55:
        for i,k in enumerate([2,3,4,5]):
            note('harp',start+4+i*.48,chord[k]+12,2,.06,.4)
for n, phrase in enumerate([a,b,a,b,c,b,a,b]):
    for j,(on,pitch,length) in enumerate(phrase):
        lead = 'felt' if n in [0,3,7] else 'flute'
        if n==7 and on>20: continue
        note(lead,48*n+on,pitch+(12 if n in [0,7] else 0),length,.18 if lead=='flute' else .20,.21)
        if n in [3,5,6] and j%2==0: note('felt',48*n+on+.08,pitch-12,length,.118,-.23)
# Circular stereo room response. Retain the decay over the loop boundary.
for ch in range(2):
    t = time(3)
    ir = filtered(t,230,6200)*np.exp(-t*2.24)
    ir[:960] = 0
    ir /= np.linalg.norm(ir)
    wet = signal.fftconvolve(track[:,ch],ir)
    wet[:len(ir)-1] += wet[len(track):]
    track[:,ch] += .34*wet[:len(track)]

def export(name, samples, peak):
    data = np.array(samples/np.max(np.abs(samples))*peak,dtype='<f4')
    if name != 'ford':
        from scipy.io.wavfile import write
        write(ROOT/(name+'.wav'), RATE, (data*32767).astype('<i2'))
        return
    subprocess.run(['ffmpeg','-v','error','-y','-f','f32le','-ar',str(RATE),'-ac',str(1 if data.ndim==1 else 2),
                    '-i','-','-map_metadata','-1','-c:a','libmp3lame','-q:a','2', str(ROOT/(name+'.mp3'))],
                   input=data.tobytes(),check=True)

ROOT.mkdir(exist_ok=True)
export('ford',track,.76)
t = time(16)
wind = (.032*filtered(t,110,700)+.045*filtered(t,1800,6400))*(.81+.17*np.sin(TAU*t/8)+.13*np.sin(TAU*t*5/16))
for i in range(21):
    start = rng.integers(0,len(wind)-RATE//2)
    u = time(rng.uniform(.07,.4))
    wind[start:start+len(u)] += .043*np.sin(TAU*rng.uniform(270,890)*(u+.48*u**2))*np.sin(np.pi*u/u[-1])**2
export('brook',wind,.59)
for k, notes in enumerate([[1319,1760],[1480,1760,2217],[880,1109,1319,1760]]):
    clip = time(1.82)*0
    for i,f in enumerate(notes):
        u=time(.29 if k<2 else 1.1)
        ph=TAU*f*(u+(.18*u**2-.42*u**3 if k<2 else 0))
        off=int(i*(.118 if k<2 else .19)*RATE)
        clip[off:off+len(u)] += (np.sin(ph)+.12*np.sin(2.008*ph))*(1-np.exp(-190*u))*np.exp(-5.5*u)*np.cos(np.pi*u/(2*u[-1]))**2
    export(['call','answer','seed'][k],clip[:off+len(u)],.52)
