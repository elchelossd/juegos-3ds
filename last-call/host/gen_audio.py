"""Genera los efectos (PCM16 mono, 22050 Hz) en data/. Todo es sintesis propia.
Uso: python3 host/gen_audio.py [carpeta para copias .wav]"""
import math, random, struct, sys, wave, os
R = 22050; TAU = 2*math.pi; random.seed(7)
hz = lambda m: 440*2**((m-69)/12)
def note(buf, at, dur, m, vol, harm, decay, wrap=False, slide=0):
    n = int(dur*R); s = int(at*R); f = hz(m); ph = 0; L = len(buf)
    for i in range(n):
        t = i/R; ph += TAU*f*(1+slide*t)/R
        env = min(1, t/.004)*math.exp(-t*decay)*min(1, (n-i)/(.02*R))
        v = sum(a*math.sin(ph*k) for k, a in harm)*env*vol
        if wrap: buf[(s+i) % L] += v
        elif s+i < L: buf[s+i] += v
def noise(buf, at, dur, vol, decay, lp, wrap=False, swell=False):
    n = int(dur*R); s = int(at*R); y = 0; L = len(buf)
    for i in range(n):
        x = random.uniform(-1, 1); y += lp*(x-y); t = i/R
        env = math.sin(math.pi*i/n)**2 if swell else math.exp(-t*decay)*min(1, i/40)*min(1, (n-i)/200)
        v = (y if swell or lp < .5 else x-y)*env*vol
        if wrap: buf[(s+i) % L] += v
        elif s+i < L: buf[s+i] += v
def save(name, buf, peak):
    k = peak*32767/max(abs(v) for v in buf); pcm = b''.join(struct.pack('<h', round(v*k)) for v in buf)
    open(f'data/{name}.bin', 'wb').write(pcm)
    if len(sys.argv) > 1:
        with wave.open(os.path.join(sys.argv[1], name+'.wav'), 'wb') as w:
            w.setparams((1, 2, R, 0, 'NONE', '')); w.writeframes(pcm)
    print(f'{name}: {len(buf)/R:.2f} s')
BASS = [(1, 1), (2, .6), (3, .3), (4, .12)]; EP = [(1, 1), (2, .25), (4, .12)]; VIBE = [(1, 1), (4, .22)]
BELL = [(1, 1), (2.76, .5), (5.4, .25)]
# --- efectos ---
def fx(name, dur, peak, f):
    b = [0.0]*int(dur*R); f(b); save(name, b, peak)
fx('click', .07, .45, lambda b: note(b, 0, .07, 79, 1, EP, 50))
fx('swap', .16, .40, lambda b: noise(b, 0, .16, 1, 0, .22, swell=True))
fx('clink', .55, .60, lambda b: (note(b, 0, .5, 98, 1, BELL, 10), note(b, .05, .5, 101, .7, BELL, 11)))
def gulp(b):
    for i in range(3): note(b, i*.17, .12, 50+i*2, 1, [(1, 1), (2, .5), (3, .2)], 9, slide=7)
fx('gulp', .52, .85, gulp)
fx('card', .35, .50, lambda b: [note(b, i*.055, .22, m, 1, VIBE, 14) for i, m in enumerate((81, 86, 90))])
fx('coin', .40, .50, lambda b: (note(b, 0, .1, 88, .8, VIBE, 12), note(b, .08, .32, 93, 1, VIBE, 9)))
def candle(b):
    noise(b, 0, .5, .9, 0, .12, swell=True)
    for i, m in enumerate((69, 74, 81)): note(b, .35+i*.16, .8, m, .5, BELL, 4)
fx('candle', 1.5, .65, candle)
def win(b):
    for i, m in enumerate((62, 66, 69, 74, 78)): note(b, i*.11, .5, m, .7, EP, 5)
    for m in (62, 69, 74, 78, 81): note(b, .60, 1.2, m, .5, EP, 2.5)
fx('win', 1.85, .80, win)
def lose(b):
    for i, m in enumerate((62, 61, 60)): note(b, i*.30, .34, m, .8, BASS, 3)
    note(b, .90, 1.1, 57, 1, BASS, 1.8, slide=-.25)
fx('lose', 2.05, .80, lose)
